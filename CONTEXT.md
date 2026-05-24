# backend-tablet

## Origen

Este proyecto nació de una conversación sobre ejecutar un bot de Telegram
(`y2-bot-telegram`) en una tablet vieja con Alpine Linux ARMv7, kernel 3.0.101
y solo 808 MiB de RAM. El bot existente usaba Python 3.12 + FastAPI +
python-telegram-bot + Google APIs + yt-dlp + Pillow + cryptography,
dependencias demasiado pesadas para ese hardware.

## Especificaciones del target

- **OS:** Alpine Linux v3.23
- **Arquitectura:** armv7l (32-bit)
- **Kernel:** 3.0.101
- **RAM:** 808 MiB total (~313 MiB libres)
- **Almacenamiento:** 3.94 GiB (rootfs read-only)
- **CPU:** Espresso10 (Cortex-A8 ~1 GHz)

## Decisión técnica

En lugar del stack Python pesado, se optó por un backend REST escrito en
**C con sockets puros**, compilado estáticamente con musl:

- Sin dependencias externas (no libmicrohttpd, no libevent, no Python)
- Binario estático de ~30 KB
- Consumo de RAM de ~2-5 MB
- Compilación con `gcc -static -Os -s`
- Uso de scripts ash (via `popen()`) para delegar la recolección de
  métricas del sistema y notificaciones Telegram

## Objetivo del proyecto

Servir como backend ligero para una web app o mobile app, corriendo en la
tablet como servidor casero 24/7. Los datos se persisten en archivos JSON
planos. No hay autenticación (solo LAN) ni TLS (se puede poner un proxy
reverso aparte si se necesita exponer a internet).

## Endpoints

| Método | Ruta              | Descripción                        |
|--------|--------------------|-------------------------------------|
| GET    | /api/ping          | Health check                        |
| GET    | /api/status        | Métricas del sistema                |
| GET    | /api/notes         | Lista notas                         |
| POST   | /api/notes         | Crea nota                           |
| DELETE | /api/notes/{id}    | Elimina nota                        |
| POST   | /api/telegram      | Envía mensaje a Telegram            |
| GET    | /api/logs          | Últimas N líneas del log del sistema |

## Autor

Creado con opencode (https://opencode.ai)
