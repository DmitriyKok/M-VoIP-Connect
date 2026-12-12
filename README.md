# Mumble VoIP — клиент для Windows

Клиент [Mumble](https://www.mumble.info) для подключения к голосовым серверам [mumble-voip.com](https://mumble-voip.com).

Текущая версия: **1.5.944** (Windows x64).

## Скачать

- **Установщик (EXE)** — [mumble_client-1.5.944-x64.exe](https://github.com/DmitriyKok/mumble-voip-client/releases/download/v1.5.944/mumble_client-1.5.944-x64.exe)
- **MSI-пакет** — [mumble_client-1.5.944-x64.msi](https://github.com/DmitriyKok/mumble-voip-client/releases/download/v1.5.944/mumble_client-1.5.944-x64.msi)

Установщик включает MSI-пакет и Microsoft Visual C++ Runtime — отдельно скачивать их не нужно.

## Установка

1. Скачайте mumble_client-1.5.944-x64.exe.
2. Запустите его и следуйте инструкциям мастера установки.
3. После установки запустите **Mumble** из меню «Пуск» и подключитесь к серверу.

Для установки требуются права администратора.

## Контрольные суммы SHA-256

| Файл | SHA-256 |
| --- | --- |
| `mumble_client-1.5.944-x64.exe` | `05DD28B98DBBC4122ABF7D67F9A1824591CFB4F5B832197DF1AC9A23D400FF8B` |
| `mumble_client-1.5.944-x64.msi` | `9F628DC1EB84E7B766EF0D8DC2A74B03343AEDC65999DD8115E63FD0F612BCE2` |

Проверить сумму в Windows можно командой:

```powershell
Get-FileHash .\mumble_client-1.5.944-x64.exe -Algorithm SHA256
```

Установщик не подписан цифровой подписью, поэтому Windows SmartScreen может показать предупреждение.
