# MalVK 0.9.1 Forge R2

**Предварительный выпуск · Pre-release · Android ARM64 · Mali Kbase**

**Основная сборка для тестов.** Начните с неё на запасном устройстве. Сохраняет синхронное ожидание M1. Прогрев обычных и пакетных BC-текстур разделён, свободная память команд освобождается быстрее при нехватке RAM. Объединение соседних диапазонов помогает избегать лишних ожиданий при загрузке тайлов.

На OnePlus Nord CE5 (CPH2719, Mali-G615 MC6) проверены запись и чтение 65 536 байт через GPU. Изменения скорости записи команд измерялись на ПК с имитацией GPU. Игровой FPS, качество декодирования BC и длительная стабильность на телефоне не проверены.

**Baseline for testing on a spare device.** Keeps synchronous M1 presentation. Separates BC warmup jobs, trims idle command memory under pressure and merges adjacent attachment ranges. A 64 KiB GPU readback passed on the OnePlus Nord CE5. Command recording benchmarks used a PC shim. In-game FPS, BC image quality and sustained stability remain unverified.

| Проверено / Evidence | Оценка / Score |
| --- | --- |
| Игровая производительность / Game FPS | Нет данных / Unmeasured |
| Совместимость / Compatibility checks | ★☆☆☆☆ |
| Охват устройств / Device coverage | ★☆☆☆☆ |

[Шкала и сравнение](https://github.com/qonturr/MalVK/blob/main/README.ru.md) · [Rating guide](https://github.com/qonturr/MalVK/blob/main/README.md)

**Риск системного сбоя.** На старой версии 0.7 произошёл kernel panic. Причина первичной ошибки GPU не установлена. Не используйте основной телефон или устройство, на котором уже были системные артефакты. При зависании, перезагрузке или искажениях прекратите тест и вернитесь к системному драйверу.

**Risk of a system crash.** An older 0.7 test triggered a kernel panic. The initial GPU fault remains unexplained. Avoid primary and previously affected phones. Stop on hangs, reboots or system-wide corruption and revert to the system driver.

**[Скачать драйвер / Download driver](https://github.com/qonturr/MalVK/releases/download/v0.9.1-forge-r2/MalVK-0.9.1-Forge-R2-Mali.zip)** · `MalVK-0.9.1-Forge-R2-Mali.zip`

Проверьте SHA-256 и импортируйте ZIP целиком через выбор локального драйвера. Архивы Source code для установки не подходят.

Verify SHA-256 and import the intact driver ZIP in the local GPU driver picker. GitHub source archives are for development only.

SHA-256 `1b002fca20b53b3e20ce356977368103303ad50d2aab64c10859c04b9290bbf1`

## Source and validation

Use the Mesa revision and Android profile in [SOURCE.json](SOURCE.json) with NDK r28c. Apply the decompressed [p0175 base patch](https://github.com/qonturr/MalVK/releases/download/v0.9.1-forge-r2/kbase-p0175.patch.gz), then [malvk.patch](malvk.patch) once. Both Forge patches are complete deltas from the same p0175 base. Do not stack them. Build dates can change binary hashes.

The host suite covered 240 recordings with default settings and 240 with experimental WLS reuse across eight architecture targets, plus 60 allocation failure cases. Only one physical phone was checked. The included C probe fills and reads back a Vulkan buffer.

Based on Mesa PanVK and zenithblue-oss/panvk-kbase-android. [Notices](../../archive/UPSTREAM-NOTICE.md) · [Mesa copyright](../../archive/MESA-LICENSE.rst) · [Licenses](../../archive/licenses/)
