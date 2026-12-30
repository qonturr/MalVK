# MalVK 0.9.3 Forge R4

**[M1](https://github.com/qonturr/MalVK/releases/download/v0.9.3-forge-r4/MalVK-0.9.3-Forge-R4-M1-Mali.zip)** · **[Auto](https://github.com/qonturr/MalVK/releases/download/v0.9.3-forge-r4/MalVK-0.9.3-Forge-R4-Mali.zip)** · [SHA-256](https://github.com/qonturr/MalVK/releases/download/v0.9.3-forge-r4/SHA256SUMS.txt)

**GameHub — выбирайте M1.** В этом ZIP отключено создание второго Vulkan-контекста. В R3 отмечены вылеты Brick Rigs и Content Warning. В R4 Auto эти игры выбирают M1 по имени или Steam ID. Если лаунчер скрывает игру, защита может не сработать.

**Auto экспериментальная.** На Mali CSF v10–14 с Kbase она проверяет штатный Vulkan ARM, timeline и SYNC_FD без привязки к модели. При отказе проверки используется M1. Сбой загрузчика может завершить игру до возврата на M1. Изменены учёт зависимостей тайлов и прогрев BC-текстур.

**Проверки R4 Auto** · совместимость ★★★☆☆ · охват устройств ★☆☆☆☆ · прирост FPS не измерен. На OnePlus CPH2719 обе игры дошли до меню в GameHub через M1. Отдельный ZIP M1 проверен при сборке. Длительных игровых тестов нет. Импортируйте ZIP целиком. При системных артефактах, зависании или перезагрузке прекратите тесты.

---

**Choose M1 for GameHub.** This package omits secondary Vulkan initialization. R3 crashes were reported in Brick Rigs and Content Warning. Auto selects M1 for both by application name or Steam ID. Launchers can hide this information.

**Auto is experimental.** On Kbase CSF v10–14 it checks ARM Vulkan, timeline and SYNC_FD support without a phone allowlist. Failed checks fall back to M1. A loader crash can terminate the process before fallback. R4 also revises tile dependency tracking and BC texture warmup.

**R4 Auto checks** · compatibility ★★★☆☆ · device coverage ★☆☆☆☆ · gameplay FPS unmeasured. Both games reached their menus on OnePlus CPH2719 in GameHub using the M1 path. Standalone M1 ZIP verified at build time only. No extended gameplay tests. Import the intact driver ZIP. Stop testing on system artifacts, hangs or reboots.

## Source

Use SOURCE.json and NDK r28c. Apply the decompressed kbase-p0175.patch.gz to the indicated Mesa revision followed by malvk.patch. For M1 insert an unconditional return NULL at the start of mv_bridge_get in malvk_bridge.h before compiling panvk_wsi.c. The probes check native synchronization and buffer release only.
