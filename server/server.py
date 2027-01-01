#!/usr/bin/env python3
"""
Circl3DS Online Master & Relay Server
Servidor Maestro y Relay ligero para multijugador en línea de Circl3DS.
Totalmente autónomo con Python 3 estándar (sin dependencias externas).

Puertos por defecto:
- UDP 34567: Señalización de salas, ping/RTT, estado de lobby, gameplay en vivo
             y transferencia de beatmaps por chunks (NAT-friendly).
- TCP 34568: Relay TCP opcional con colas no bloqueantes para transferencias legacy.
"""

import sys
import socket
import select
import struct
import time
import threading

MULTI_UDP_PORT = 34567
MULTI_TCP_PORT = 34568
MULTI_MAGIC_UDP = 0x43334453  # "C3DS"
MULTI_MAGIC_TCP = 0x43334454  # "C3DT"

# Packet Types
PKT_DISCOVER_PING  = 1
PKT_LOBBY_STATE    = 2
PKT_PLAYER_UPDATE  = 3
PKT_START_MATCH    = 4
PKT_LIVE_GAMEPLAY  = 5
PKT_QUEUE_ADD      = 6
PKT_MATCH_FINISH   = 7
PKT_FILE_REQ       = 8
PKT_FILE_HEADER    = 9
PKT_FILE_CHUNK     = 10
PKT_FILE_ACK       = 11
PKT_ROOM_CLOSED    = 12
PKT_PLAYER_LEAVE   = 13
PKT_RETURN_LOBBY   = 14
PKT_MATCH_LOADED   = 15
PKT_MATCH_GO       = 16
PKT_SERVER_PING    = 17
PKT_SERVER_PONG    = 18

LOBBY_ROOM_ID_OFFSET = 1373
LOBBY_WITH_ROOM_ID_LEN = 1377
PLAYER_UPDATE_EXT_OFFSET = 34
PLAYER_UPDATE_ROOM_LEN = 38
CLIENT_TIMEOUT_SEC = 15.0
ROOM_HIDE_SEC = 6.0
ROOM_EXPIRE_SEC = 10.0


class Room:
    def __init__(self, room_id, host_addr):
        self.room_id = room_id
        self.host_addr = host_addr
        self.last_seen = time.time()
        self.last_lobby_state = None
        self.clients = set()          # set of (ip, port)
        self.client_last_seen = {}    # (ip, port) -> timestamp
        self.file_client_addr = None  # last client requesting UDP beatmap chunks


class Circl3dsRelayServer:
    def __init__(self, host="0.0.0.0", udp_port=MULTI_UDP_PORT, tcp_port=MULTI_TCP_PORT):
        self.host = host
        self.udp_port = udp_port
        self.tcp_port = tcp_port
        self.rooms = {}            # host_addr -> Room
        self.rooms_by_id = {}      # room_id -> Room
        self.client_to_room = {}   # client_addr -> Room
        self.next_fallback_id = 1
        self.running = True
        self.lock = threading.Lock()

    def _safe_sendto(self, udp_sock, data, addr):
        try:
            udp_sock.sendto(data, addr)
        except Exception:
            pass

    def _cleanup_room(self, host_addr):
        room = self.rooms.pop(host_addr, None)
        if not room:
            return
        if self.rooms_by_id.get(room.room_id) is room:
            self.rooms_by_id.pop(room.room_id, None)
        for c in list(room.clients):
            if self.client_to_room.get(c) is room:
                self.client_to_room.pop(c, None)
        room.clients.clear()
        room.client_last_seen.clear()
        print(f"[CLEANUP] Sala #{room.room_id} de {host_addr[0]}:{host_addr[1]} eliminada")

    def _expire_stale(self, now):
        for h_addr, r in list(self.rooms.items()):
            if now - r.last_seen > ROOM_EXPIRE_SEC:
                self._cleanup_room(h_addr)
                continue
            for c_addr in list(r.clients):
                last_c = r.client_last_seen.get(c_addr, 0.0)
                if now - last_c > CLIENT_TIMEOUT_SEC:
                    r.clients.discard(c_addr)
                    r.client_last_seen.pop(c_addr, None)
                    if r.file_client_addr == c_addr:
                        r.file_client_addr = None
                    if self.client_to_room.get(c_addr) is r:
                        self.client_to_room.pop(c_addr, None)

    def _register_client_in_room(self, addr, room, now):
        prev = self.client_to_room.get(addr)
        if prev is not None and prev is not room:
            prev.clients.discard(addr)
            prev.client_last_seen.pop(addr, None)
            if prev.file_client_addr == addr:
                prev.file_client_addr = None
        self.client_to_room[addr] = room
        room.clients.add(addr)
        room.client_last_seen[addr] = now

    def _resolve_target_room(self, addr, target_room_id):
        if target_room_id != 0:
            room = self.rooms_by_id.get(target_room_id)
            if room is not None:
                return room
        room = self.client_to_room.get(addr)
        if room is not None and room.host_addr in self.rooms:
            return room
        if target_room_id == 0 and len(self.rooms) == 1:
            return next(iter(self.rooms.values()))
        return None

    def run_udp(self):
        udp_sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        udp_sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        udp_sock.bind((self.host, self.udp_port))
        print(f"[UDP] Servidor de señalización y relay activo en {self.host}:{self.udp_port}")

        while self.running:
            try:
                rlist, _, _ = select.select([udp_sock], [], [], 0.5)
                now = time.time()
                if not rlist:
                    with self.lock:
                        self._expire_stale(now)
                    continue

                data, addr = udp_sock.recvfrom(2048)
                if len(data) < 8:
                    continue

                magic, pkt_type, sender_slot, seq = struct.unpack_from("<IBBH", data, 0)
                if magic != MULTI_MAGIC_UDP:
                    continue

                with self.lock:
                    # 0. Ping/Pong ligero de conectividad y RTT
                    if pkt_type == PKT_SERVER_PING:
                        payload = data[8:12] if len(data) >= 12 else b"\x00\x00\x00\x00"
                        pong = struct.pack("<IBBH", MULTI_MAGIC_UDP, PKT_SERVER_PONG, sender_slot, seq) + payload
                        self._safe_sendto(udp_sock, pong, addr)
                        continue

                    # 1. Petición del buscador de salas (Browser Discover Ping)
                    if pkt_type == PKT_DISCOVER_PING:
                        if sender_slot == 0xFF:
                            active_rooms = []
                            for h_addr, r in list(self.rooms.items()):
                                if now - r.last_seen < ROOM_HIDE_SEC and r.last_lobby_state:
                                    active_rooms.append(r)
                                elif now - r.last_seen >= ROOM_EXPIRE_SEC:
                                    self._cleanup_room(h_addr)
                            for r in active_rooms:
                                self._safe_sendto(udp_sock, r.last_lobby_state, addr)
                            continue

                        room = self.client_to_room.get(addr)
                        if room is not None:
                            room.client_last_seen[addr] = now
                            self._safe_sendto(udp_sock, data, room.host_addr)
                        elif len(self.rooms) == 1:
                            room = next(iter(self.rooms.values()))
                            self._register_client_in_room(addr, room, now)
                            self._safe_sendto(udp_sock, data, room.host_addr)

                    # 2. El Host envía estado del Lobby (LOBBY_STATE)
                    elif pkt_type == PKT_LOBBY_STATE:
                        parsed_room_id = 0
                        if len(data) >= LOBBY_WITH_ROOM_ID_LEN:
                            parsed_room_id = struct.unpack_from("<I", data, LOBBY_ROOM_ID_OFFSET)[0]

                        room = self.rooms.get(addr)
                        if not room:
                            if parsed_room_id == 0:
                                parsed_room_id = self.next_fallback_id
                                self.next_fallback_id += 1
                            room = Room(parsed_room_id, addr)
                            self.rooms[addr] = room
                            self.rooms_by_id[room.room_id] = room
                            print(f"[LOBBY] Nueva sala #{room.room_id} creada por {addr[0]}:{addr[1]}")
                        elif parsed_room_id != 0 and parsed_room_id != room.room_id:
                            if self.rooms_by_id.get(room.room_id) is room:
                                self.rooms_by_id.pop(room.room_id, None)
                            room.room_id = parsed_room_id
                            self.rooms_by_id[room.room_id] = room

                        room.last_seen = now
                        room.last_lobby_state = data

                        for client_addr in list(room.clients):
                            if client_addr != addr:
                                self._safe_sendto(udp_sock, data, client_addr)

                    # 3. Paquetes provenientes de un Cliente hacia el Host
                    elif pkt_type in (PKT_PLAYER_UPDATE, PKT_QUEUE_ADD, PKT_MATCH_LOADED, PKT_PLAYER_LEAVE):
                        target_room_id = 0
                        if pkt_type == PKT_PLAYER_UPDATE and len(data) >= PLAYER_UPDATE_ROOM_LEN:
                            target_room_id = struct.unpack_from("<I", data, PLAYER_UPDATE_EXT_OFFSET)[0]

                        room = self._resolve_target_room(addr, target_room_id)
                        if room:
                            was_member = addr in room.clients
                            self._register_client_in_room(addr, room, now)
                            if not was_member:
                                print(f"[CLIENT] Jugador {addr[0]}:{addr[1]} unido a sala #{room.room_id}")

                            if pkt_type == PKT_PLAYER_LEAVE:
                                room.clients.discard(addr)
                                room.client_last_seen.pop(addr, None)
                                if room.file_client_addr == addr:
                                    room.file_client_addr = None
                                self.client_to_room.pop(addr, None)
                                print(f"[CLIENT] Jugador {addr[0]}:{addr[1]} salió de la sala #{room.room_id}")

                            self._safe_sendto(udp_sock, data, room.host_addr)

                    # 4. Transferencia de beatmaps por UDP (NAT-friendly relay)
                    elif pkt_type in (PKT_FILE_REQ, PKT_FILE_ACK):
                        room = self.client_to_room.get(addr)
                        if room:
                            room.client_last_seen[addr] = now
                            room.file_client_addr = addr
                            self._safe_sendto(udp_sock, data, room.host_addr)

                    elif pkt_type in (PKT_FILE_HEADER, PKT_FILE_CHUNK):
                        room = self.rooms.get(addr)
                        if room:
                            room.last_seen = now
                            if room.file_client_addr and room.file_client_addr in room.clients:
                                self._safe_sendto(udp_sock, data, room.file_client_addr)
                            else:
                                for client_addr in list(room.clients):
                                    self._safe_sendto(udp_sock, data, client_addr)

                    # 5. Paquete de inicio / control / cierre emitido por el Host
                    elif pkt_type in (PKT_START_MATCH, PKT_MATCH_GO, PKT_ROOM_CLOSED, PKT_RETURN_LOBBY):
                        room = self.rooms.get(addr)
                        if room:
                            room.last_seen = now
                            for client_addr in list(room.clients):
                                self._safe_sendto(udp_sock, data, client_addr)
                            if pkt_type == PKT_ROOM_CLOSED:
                                print(f"[LOBBY] Sala #{room.room_id} cerrada por el Host {addr[0]}:{addr[1]}")
                                self._cleanup_room(addr)

                    # 6. Sincronización en vivo de Gameplay (LIVE_GAMEPLAY)
                    elif pkt_type == PKT_LIVE_GAMEPLAY:
                        if addr in self.rooms:
                            room = self.rooms[addr]
                            room.last_seen = now
                            for client_addr in list(room.clients):
                                self._safe_sendto(udp_sock, data, client_addr)
                        else:
                            room = self.client_to_room.get(addr)
                            if room:
                                room.client_last_seen[addr] = now
                                self._safe_sendto(udp_sock, data, room.host_addr)
                                for other_client in list(room.clients):
                                    if other_client != addr:
                                        self._safe_sendto(udp_sock, data, other_client)

                    self._expire_stale(now)

            except Exception as e:
                if self.running:
                    print(f"[UDP Error] {e}")

        udp_sock.close()

    def _close_pair(self, pair, active_transfers, out_bufs):
        for sock in pair:
            out_bufs.pop(sock, None)
            try:
                sock.close()
            except Exception:
                pass
        if pair in active_transfers:
            active_transfers.remove(pair)

    def run_tcp(self):
        """
        Relay TCP opcional para descargas de canciones entre consolas con colas
        no bloqueantes (evita BlockingIOError y busy-spin si un host se desconecta).
        """
        tcp_sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        tcp_sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        tcp_sock.bind((self.host, self.tcp_port))
        tcp_sock.listen(8)
        tcp_sock.setblocking(False)
        print(f"[TCP] Relay de canciones activo en {self.host}:{self.tcp_port}")

        active_transfers = []  # lista de [sock1, sock2]
        out_bufs = {}          # sock -> bytearray pendiente de enviar
        pending_host = None

        while self.running:
            try:
                rlist = [tcp_sock]
                wlist = []
                for pair in active_transfers:
                    for s in pair:
                        rlist.append(s)
                        if out_bufs.get(s):
                            wlist.append(s)
                if pending_host is not None:
                    rlist.append(pending_host)

                readable, writable, exceptional = select.select(rlist, wlist, rlist, 0.5)

                for s in readable:
                    if s is tcp_sock:
                        try:
                            client_s, c_addr = tcp_sock.accept()
                            client_s.setblocking(False)
                        except BlockingIOError:
                            continue
                        print(f"[TCP Connect] Conexión entrante desde {c_addr}")
                        if pending_host is None:
                            pending_host = client_s
                        else:
                            active_transfers.append([pending_host, client_s])
                            out_bufs[pending_host] = bytearray()
                            out_bufs[client_s] = bytearray()
                            print("[TCP Relay] Emparejada transferencia de beatmap entre dos consolas.")
                            pending_host = None
                    elif s is pending_host:
                        # Detectar EOF/desconexión del socket en espera para evitar CPU spin al 100%
                        try:
                            peek = pending_host.recv(1, socket.MSG_PEEK)
                            if not peek:
                                print("[TCP Relay] Host en espera desconectado antes de emparejar.")
                                pending_host.close()
                                pending_host = None
                        except BlockingIOError:
                            pass
                        except Exception:
                            try:
                                pending_host.close()
                            except Exception:
                                pass
                            pending_host = None
                    else:
                        for pair in list(active_transfers):
                            if s in pair:
                                other = pair[1] if s is pair[0] else pair[0]
                                try:
                                    chunk = s.recv(16384)
                                    if not chunk:
                                        if not out_bufs.get(other):
                                            self._close_pair(pair, active_transfers, out_bufs)
                                            print("[TCP Relay] Transferencia finalizada.")
                                        break
                                    buf = out_bufs.setdefault(other, bytearray())
                                    if len(buf) < 4 * 1024 * 1024:
                                        buf.extend(chunk)
                                except BlockingIOError:
                                    pass
                                except Exception:
                                    self._close_pair(pair, active_transfers, out_bufs)
                                    break
                                break

                for s in writable:
                    buf = out_bufs.get(s)
                    if not buf:
                        continue
                    try:
                        sent = s.send(buf)
                        if sent > 0:
                            del buf[:sent]
                    except BlockingIOError:
                        pass
                    except Exception:
                        for pair in list(active_transfers):
                            if s in pair:
                                self._close_pair(pair, active_transfers, out_bufs)
                                break

                for s in exceptional:
                    if s is pending_host:
                        try:
                            pending_host.close()
                        except Exception:
                            pass
                        pending_host = None
                        continue
                    for pair in list(active_transfers):
                        if s in pair:
                            self._close_pair(pair, active_transfers, out_bufs)
                            break

            except Exception as e:
                if self.running:
                    print(f"[TCP Error] {e}")

        if pending_host is not None:
            try:
                pending_host.close()
            except Exception:
                pass
        for pair in list(active_transfers):
            self._close_pair(pair, active_transfers, out_bufs)
        tcp_sock.close()

    def start(self):
        t_udp = threading.Thread(target=self.run_udp, daemon=True)
        t_tcp = threading.Thread(target=self.run_tcp, daemon=True)
        t_udp.start()
        t_tcp.start()
        print("=" * 65)
        print(" Circl3DS Master & Relay Server está en funcionamiento.")
        print(f" - Esperando paquetes/relay en puerto UDP {self.udp_port}")
        print(f" - Esperando transferencias legacy en puerto TCP {self.tcp_port}")
        print(" Presiona Ctrl + C para detener.")
        print("=" * 65)
        try:
            while True:
                time.sleep(1)
        except KeyboardInterrupt:
            print("\nDeteniendo servidor...")
            self.running = False
            t_udp.join(timeout=1.5)
            t_tcp.join(timeout=1.5)
            print("Servidor detenido correctamente.")


if __name__ == "__main__":
    port = MULTI_UDP_PORT
    if len(sys.argv) > 1:
        try:
            port = int(sys.argv[1])
        except ValueError:
            pass
    server = Circl3dsRelayServer(udp_port=port, tcp_port=port + 1)
    server.start()
