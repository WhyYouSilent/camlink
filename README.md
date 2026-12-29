# CamLink

CamLink — мой проект, который превращает телефон в источник видео для Windows. На iPhone или Android достаточно открыть QR-код в браузере.

**0.15.4 · открытая бета · Windows x64**

[Сайт](https://whyyousilent.github.io/camlink/) · [Установщик](https://github.com/WhyYouSilent/camlink/releases/latest/download/CamLink-Setup.exe) · [Portable ZIP](https://github.com/WhyYouSilent/camlink/releases/latest/download/CamLink-Portable.zip) · [SHA-256](https://github.com/WhyYouSilent/camlink/releases/latest/download/SHA256.txt)

Видео и звук идут по локальной сети. Для OBS Studio можно использовать источник «Браузер». Для видеозвонков сейчас нужен установленный драйвер OBS Virtual Camera; после его установки запускать OBS Studio необязательно. Собственную виртуальную камеру CamLink я пока разрабатываю.

В 0.15.4 я исправил поворот и зеркальное отображение кадра, доработал WebRTC и браузерные источники OBS. Фактическое разрешение и FPS зависят от устройства, браузера и сети.

Обновления проверяются при запуске и раз в сутки; настройка доступна в трее. Программа проверяет подпись выпуска, но Windows Authenticode у сборки пока нет. Используйте доверенную локальную сеть и не публикуйте QR-код трансляции.

В этом репозитории находится сайт проекта. Готовые сборки — в Releases.
