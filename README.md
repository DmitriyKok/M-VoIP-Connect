# Mumble VoIP — клиент для Windows

Клиент [Mumble](https://www.mumble.info) для подключения к голосовым серверам [mumble-voip.com](https://mumble-voip.com).

Текущая версия: **1.5.942** (Windows x64).

## Скачать

- **Установщик (EXE)** — [mumble_client-1.5.942-x64.exe](https://github.com/DmitriyKok/mumble-voip-client/releases/latest/download/mumble_client-1.5.942-x64.exe)
- **MSI-пакет** — [mumble_client-1.5.942-x64.msi](https://github.com/DmitriyKok/mumble-voip-client/releases/latest/download/mumble_client-1.5.942-x64.msi)

Установщик уже включает MSI-пакет и Microsoft Visual C++ Runtime — отдельно ничего скачивать не нужно.

## Установка

1. Скачайте `mumble_client-1.5.942-x64.exe`.
2. Запустите файл и следуйте инструкциям мастера установки.
3. После установки запустите **Mumble** из меню «Пуск» и подключитесь к своему серверу.

Для установки нужны права администратора.

## Контрольные суммы SHA-256

| Файл | SHA-256 |
| --- | --- |
| `mumble_client-1.5.942-x64.exe` | `10A7FBFA025031BF67249234C34BB84C69C53A9F91B75407B346DE6D1AEBAC4F` |
| `mumble_client-1.5.942-x64.msi` | `5B69CF330EAAC719AC6E3AF533B1D49DB968BE8F75B9ACEFBE9649873E91D618` |

Проверить сумму в Windows можно командой:

```powershell
Get-FileHash .\mumble_client-1.5.942-x64.exe -Algorithm SHA256
```

## Примечания

- Установщик не подписан цифровой подписью, поэтому Windows SmartScreen может показать предупреждение при запуске.
- Клиент основан на проекте [Mumble](https://www.mumble.info), распространяется по лицензии BSD-3-Clause.
