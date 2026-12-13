# M-VoIP Connect — клиент для Windows

Голосовой клиент M-VoIP Connect (совместимый с серверами Mumble) для подключения к голосовым серверам [mumble-voip.com](https://mumble-voip.com).

Текущая версия: **1.5.945** (Windows x64).

## Скачать

- **Установщик (EXE)** — [mumble_client-1.5.945-x64.exe](https://github.com/DmitriyKok/M-VoIP-Connect/releases/download/v1.5.945/mumble_client-1.5.945-x64.exe)
- **MSI-пакет** — [mumble_client-1.5.945-x64.msi](https://github.com/DmitriyKok/M-VoIP-Connect/releases/download/v1.5.945/mumble_client-1.5.945-x64.msi)

Установщик включает MSI-пакет и Microsoft Visual C++ Runtime — отдельно скачивать их не нужно.

## Установка

1. Скачайте mumble_client-1.5.945-x64.exe.
2. Запустите его и следуйте инструкциям мастера установки.
3. После установки запустите **M-VoIP Connect** из меню «Пуск» и подключитесь к серверу.

Для установки требуются права администратора.

## Контрольные суммы SHA-256

| Файл | SHA-256 |
| --- | --- |
| `mumble_client-1.5.945-x64.exe` | `414155E636CD6279E38560DCAC0D96C9893E5AEFA33DF9DA78D84B346C804F15` |
| `mumble_client-1.5.945-x64.msi` | `51B772A0382E235226C5153C1A5C96A101699E9923F7D202CD1E39DD2B1BE1AE` |

Проверить сумму в Windows можно командой:

```powershell
Get-FileHash .\mumble_client-1.5.945-x64.exe -Algorithm SHA256
```

Установщик не подписан цифровой подписью, поэтому Windows SmartScreen может показать предупреждение.


## Исходный код и лицензия

Исходный код M-VoIP Connect основан на проекте [Mumble](https://github.com/mumble-voip/mumble). Copyright (C) 2005-2022 The Mumble Developers. Лицензия BSD-3-Clause: см. [LICENSE](LICENSE).
