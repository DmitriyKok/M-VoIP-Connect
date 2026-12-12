# Mumble VoIP — клиент для Windows

Клиент [Mumble](https://www.mumble.info) для подключения к голосовым серверам [mumble-voip.com](https://mumble-voip.com).

Текущая версия: **1.5.940** (Windows x64).

## Скачать

- **Установщик (EXE)** — [mumble_client-1.5.940-x64.exe](https://github.com/DmitriyKok/mumble-voip-client/releases/latest/download/mumble_client-1.5.940-x64.exe)
- **MSI-пакет** — [mumble_client-1.5.940-x64.msi](https://github.com/DmitriyKok/mumble-voip-client/releases/latest/download/mumble_client-1.5.940-x64.msi)

Установщик уже включает MSI-пакет и Microsoft Visual C++ Runtime — отдельно ничего скачивать не нужно.

## Установка

1. Скачайте `mumble_client-1.5.940-x64.exe`.
2. Запустите файл и следуйте инструкциям мастера установки.
3. После установки запустите **Mumble** из меню «Пуск» и подключитесь к своему серверу.

Для установки нужны права администратора.

## Контрольные суммы SHA-256

| Файл | SHA-256 |
| --- | --- |
| `mumble_client-1.5.940-x64.exe` | `48449CC417EA6228D262E47580E21E5ADFA104FDBF3C9CA7D854A38DF368F402` |
| `mumble_client-1.5.940-x64.msi` | `03E78C147AF5F95157205691ECE38304D757571A86A6C13BBC9471BCAB79737D` |

Проверить сумму в Windows можно командой:

```powershell
Get-FileHash .\mumble_client-1.5.940-x64.exe -Algorithm SHA256
```

## Примечания

- Установщик не подписан цифровой подписью, поэтому Windows SmartScreen может показать предупреждение при запуске.
- Клиент основан на проекте [Mumble](https://www.mumble.info), распространяется по лицензии BSD-3-Clause.
