<div align="center">
  <img src="mark.svg" alt="CamLink" width="104">
  <h1>CamLink</h1>
  <p><strong>Камера и экран телефона на ПК.</strong></p>
  <p>iPhone · Android · Windows · OBS</p>
  <p><a href="https://github.com/WhyYouSilent/camlink/releases/download/v0.15.10/CamLink-Setup.exe"><strong>Скачать CamLink 0.15.10</strong></a> &nbsp;·&nbsp; <a href="https://github.com/WhyYouSilent/camlink/releases">Все версии</a> &nbsp;·&nbsp; <a href="https://github.com/WhyYouSilent/camlink/issues">Обратная связь</a></p>
</div>

---

Я сделал CamLink, чтобы не покупать отдельную веб-камеру, если под рукой уже есть телефон. Подключайся через браузер по QR-коду, выводи видео в программы на Windows или открывай экран телефона прямо в CamLink.

## Возможности

| Режим | Подключение | Назначение |
| :--- | :--- | :--- |
| Камера телефона | HTTPS / WebRTC | Видеозвонки, OBS и предпросмотр |
| Экран Android | USB | Просмотр и опциональное управление |
| Экран iPhone | AirPlay | Просмотр в CamLink (экспериментально) |

Качество, поворот, зеркало, кадрирование, запись и статистика передачи кадров — внутри приложения. Для собственной CamLink Camera нужна Windows 11 x64. Выходные форматы 720p30, 1080p30 и 1080p60; фактическое качество зависит от телефона, сети и ПК.

## Как начать

1. Скачай [CamLink-Setup.exe](https://github.com/WhyYouSilent/camlink/releases/download/v0.15.10/CamLink-Setup.exe) и запусти обычное окно установки.
2. Для камеры подключи ПК и телефон к одной доверенной сети, отсканируй QR-код и разреши камеру в Safari или Chrome.
3. Для экрана выбери Android по USB или экспериментальный AirPlay для iPhone внутри CamLink.

## Обновления

С 0.15.9 установи 0.15.10 вручную. В новой версии есть проверка и загрузка подписанного установщика прямо из CamLink; реальный переход на следующую версию ещё предстоит проверить. Для обычной установки нужен только CamLink-Setup.exe. Не удаляй рабочую виртуальную камеру вручную при обновлении.

## Совместимость

AirPlay пока экспериментальный: требует доверенную локальную сеть, не работает при активной IP-переадресации, в том числе некоторых VPN/TUN. Реальная трансляция с iPhone в публичной 0.15.10 ещё не проверена. Прямой USB-захват экрана iPhone пока недоступен. Не отключай брандмауэр ради подключения.

[Исходники и лицензии AirPlay](airplay-source/0.15.10/README.md) · [История версий](https://github.com/WhyYouSilent/camlink/releases)

Нашёл баг или есть идея? Напиши в [Issues](https://github.com/WhyYouSilent/camlink/issues). Не отправляй личные кадры, приватные QR-коды и ссылки подключения.

<p align="center">by <a href="https://github.com/WhyYouSilent">WhyYouSilent</a></p>
