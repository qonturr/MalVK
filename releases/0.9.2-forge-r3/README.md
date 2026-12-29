# MalVK 0.9.2 Forge R3

**Предварительный выпуск · Pre-release · Android ARM64 · Mali Kbase**

**Эксперимент для OnePlus Nord CE5 (CPH2719, Mali v11).** На этой модели поток игры может вернуться к работе до завершения GPU. MalVK рисует кадр, а вторая очередь штатного Vulkan ARM передаёт Android сигнал готовности. В других конфигурациях сохраняется синхронная выдача M1. X11 не получает этот режим.

На телефоне 8 из 8 дескрипторов вернулись до сигнала. После каждого сигнала проверено 8 МиБ. Первый вызов занял 68,848 мс, медиана следующих семи составила 0,128 мс. Это тест буфера без окна. Дополнительный контекст занимает память. При потере устройства возможна задержка сигнала до уничтожения очереди. Игровой FPS, показ изображения и устойчивость в GameHub не проверены.

Чтобы отключить режим, задайте `MALVK_ASYNC_PRESENT=0` до запуска процесса или выберите [R2](https://github.com/qonturr/MalVK/releases/tag/v0.9.1-forge-r2).

**Experimental Android release for CPH2719 with Mali v11.** MalVK renders while a separate stock ARM Vulkan queue supplies a native completion fence. Other models retain M1. X11 is unchanged. Eight pending fences passed an 8 MiB readback each. The first call took 68.848 ms and the next seven had a median return time of 0.128 ms. This buffer test did not use a window. The extra context costs memory and device loss can delay completion until teardown. GameHub, game FPS and sustained stability remain unverified. Set `MALVK_ASYNC_PRESENT=0` or switch to R2 to disable.

| Проверено / Evidence | Оценка / Score |
| --- | --- |
| Игровая производительность / Game FPS | Нет данных / Unmeasured |
| Совместимость / Compatibility checks | ★★☆☆☆ |
| Охват устройств / Device coverage | ★☆☆☆☆ |

[Шкала и сравнение](https://github.com/qonturr/MalVK/blob/main/README.ru.md) · [Rating guide](https://github.com/qonturr/MalVK/blob/main/README.md)

**Риск системного сбоя.** На старой версии 0.7 произошёл kernel panic. Причина первичной ошибки GPU не установлена. Не используйте основной телефон или устройство, на котором уже были системные артефакты. При зависании, перезагрузке или искажениях прекратите тест и вернитесь к системному драйверу.

**Risk of a system crash.** An older 0.7 test triggered a kernel panic. The initial GPU fault remains unexplained. Avoid primary and previously affected phones. Stop on hangs, reboots or system-wide corruption and revert to the system driver.

**[Скачать драйвер / Download driver](https://github.com/qonturr/MalVK/releases/download/v0.9.2-forge-r3/MalVK-0.9.2-Forge-R3-Mali.zip)** · `MalVK-0.9.2-Forge-R3-Mali.zip`

Проверьте SHA-256 и импортируйте ZIP целиком через выбор локального драйвера. Архивы Source code для установки не подходят.

Verify SHA-256 and import the intact driver ZIP in the local GPU driver picker. GitHub source archives are for development only.

SHA-256 `4108a3972016f24a56e878a428f5e6a37f00bbc545fe304b5cdf815c393c0594`

## Source and validation

Use the Mesa revision and Android profile in [SOURCE.json](SOURCE.json) with NDK r28c. Apply the decompressed [p0175 base patch](https://github.com/qonturr/MalVK/releases/download/v0.9.2-forge-r3/kbase-p0175.patch.gz), then [malvk.patch](malvk.patch) once. Both Forge patches are complete deltas from the same p0175 base. Do not stack them. Build dates can change binary hashes.

The host suite covered 240 recordings with default settings and 240 with experimental WLS reuse across eight architecture targets, plus 60 allocation failure cases. Only one physical phone was checked. The included C probes exercise the stock timeline and MalVK release path without a window.

Based on Mesa PanVK and zenithblue-oss/panvk-kbase-android. [Notices](../../archive/UPSTREAM-NOTICE.md) · [Mesa copyright](../../archive/MESA-LICENSE.rst) · [Licenses](../../archive/licenses/)
