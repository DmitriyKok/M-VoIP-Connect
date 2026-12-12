# Mumble VoIP — клиент для Windows

Клиент [Mumble](https://www.mumble.info) для подключения к голосовым серверам [mumble-voip.com](https://mumble-voip.com).

Текущая версия: **1.5.941** (Windows x64).

## Скачать

- **Установщик (EXE)** — [mumble_client-1.5.941-x64.exe](https://github.com/DmitriyKok/mumble-voip-client/releases/latest/download/mumble_client-1.5.941-x64.exe)
- **MSI-пакет** — [mumble_client-1.5.941-x64.msi](https://github.com/DmitriyKok/mumble-voip-client/releases/latest/download/mumble_client-1.5.941-x64.msi)

Установщик уже включает MSI-пакет и Microsoft Visual C++ Runtime — отдельно ничего скачивать не нужно.

## Установка

1. Скачайте `mumble_client-1.5.941-x64.exe`.
2. Запустите файл и следуйте инструкциям мастера установки.
3. После установки запустите **Mumble** из меню «Пуск» и подключитесь к своему серверу.

Для установки нужны права администратора.

## Контрольные суммы SHA-256

| Файл | SHA-256 |
| --- | --- |
| `mumble_client-1.5.941-x64.exe` | `5B2C879D99C21EF5245FE4C84737A3219E6043A97ACEDF8B2985838EBC468752` |
| `mumble_client-1.5.941-x64.msi` | `170EF7BD5B3FB2FD1B3D07758E24265BBA6EF00BCE2C1362ADDFA68A4796E4A5` |

Проверить сумму в Windows можно командой:

```powershell
Get-FileHash .\mumble_client-1.5.941-x64.exe -Algorithm SHA256
```

## Примечания

- Установщик не подписан цифровой подписью, поэтому Windows SmartScreen может показать предупреждение при запуске.
- Клиент основан на проекте [Mumble](https://www.mumble.info), распространяется по лицензии BSD-3-Clause.
