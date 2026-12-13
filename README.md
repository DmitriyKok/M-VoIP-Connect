# M-VoIP Connect — клиент для Windows

Голосовой клиент M-VoIP Connect (совместимый с серверами Mumble) для подключения к голосовым серверам [mumble-voip.com](https://mumble-voip.com).

Текущая версия: **1.5.946** (Windows x64).

## Скачать

- **Установщик (EXE)** — [M-VoIP-Connect-1.5.946-x64.exe](https://github.com/DmitriyKok/M-VoIP-Connect/releases/download/v1.5.946/M-VoIP-Connect-1.5.946-x64.exe)
- **MSI-пакет** — [M-VoIP-Connect-1.5.946-x64.msi](https://github.com/DmitriyKok/M-VoIP-Connect/releases/download/v1.5.946/M-VoIP-Connect-1.5.946-x64.msi)

Установщик включает MSI-пакет и Microsoft Visual C++ Runtime — отдельно скачивать их не нужно.

Если у вас установлена версия 1.5.945, выполните эту установку вручную один раз: в старой версии сохранён прежний адрес репозитория. В 1.5.946 адрес обновлён, и дальнейшие обновления будут доступны через клиент.

## Установка

1. Скачайте M-VoIP-Connect-1.5.946-x64.exe.
2. Запустите его и следуйте инструкциям мастера установки.
3. После установки запустите **M-VoIP Connect** из меню «Пуск» и подключитесь к серверу.

Для установки требуются права администратора.

## Контрольные суммы SHA-256

| Файл | SHA-256 |
| --- | --- |
| `M-VoIP-Connect-1.5.946-x64.exe` | `8980D6C84614E7F8A31147F5062EEE31FF8C41FD00275792719B4FACA48BDB6D` |
| `M-VoIP-Connect-1.5.946-x64.msi` | `EA99ABF07CE4F683134F37565AA3F68AEB10DF5C6029AC2F296EEB51B212828E` |

Проверить сумму в Windows можно командой:

```powershell
Get-FileHash .\M-VoIP-Connect-1.5.946-x64.exe -Algorithm SHA256
```

Установщик не подписан цифровой подписью, поэтому Windows SmartScreen может показать предупреждение.


## Исходный код и лицензия

Исходный код M-VoIP Connect основан на проекте [Mumble](https://github.com/mumble-voip/mumble). Copyright (C) 2005-2022 The Mumble Developers. Лицензия BSD-3-Clause: см. [LICENSE](LICENSE).
