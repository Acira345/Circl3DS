# Circl3DS - Servidor Multijugador Online (Master & Relay)

Este servidor permite conectar partidas multijugador de **Circl3DS** a través de Internet sin requerir que los usuarios abran puertos en sus routers (NAT Bypass).

## ¿Cómo funciona?
1. **Lobby & Rooms:** Las consolas 3DS se conectan a este servidor mediante UDP. Cuando un usuario crea una sala en modo **ONLINE**, el servidor la registra por su `roomId` único y la difunde a todos los jugadores.
2. **Conectividad y RTT:** El navegador de salas envía paquetes `PKT_SERVER_PING`/`PKT_SERVER_PONG` para mostrar en tiempo real si el servidor responde y su latencia (`ms`).
3. **Gameplay en vivo:** El progreso de la partida (puntuación, combo, precisión, HP y fallos) se retransmite mediante UDP identificando a cada jugador por su `clientId` único (sin colisiones por IP compartida).
4. **Transferencia de Beatmaps:** Si a un jugador le falta la canción en modo **ONLINE**, los fragmentos del `.osu`, audio y fondo se retransmiten por UDP a través del servidor (NAT-friendly). El puerto TCP permanece disponible como relay opcional con colas no bloqueantes.

---

## Requisitos
- **Python 3.7 o superior** (No requiere instalar librerías con `pip`; usa exclusivamente la biblioteca estándar de Python).

---

## Ejecución Local o en VPS
Para iniciar el servidor en Windows puedes usar `iniciar_servidor.bat`, o en cualquier sistema ejecutar:
```bash
python3 server.py
```
Por defecto escuchará en:
- **UDP 34567** (Lobby, señalización, ping/RTT, gameplay y relay de mapas)
- **TCP 34568** (Relay TCP opcional)

Para usar otro puerto base:
```bash
python3 server.py 34567
```

---

## Configuración en Circl3DS
No necesitas editar archivos manualmente (aunque `settings.cfg` sigue siendo compatible):

1. **Desde Ajustes del juego:** Entra en **Configuración -> Juego** y edita:
   - **Servidor Relay Online** (`host` o `host:puerto` usando el teclado en pantalla).
   - **Puerto Relay Online** (`1..65535`, por defecto `34567`).
2. **Desde el Navegador Multijugador:** Entra en **Multijugador**, cambia a **Online Relay** (`SELECT` o pestaña táctil) y pulsa **START** o toca el botón de servidor para introducir la IP o dominio de tu VPS / PC.
3. **Configuración manual opcional (`sdmc:/3ds/circl3ds/settings.cfg`):**
   ```ini
   onlineServerHost=tudominio-o-ip.com
   onlineServerPort=34567
   ```
   Los saltos de línea Windows (CRLF) y espacios extra se limpian automáticamente al cargar.
