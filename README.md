<div align="center">
  <img src="mark.svg" alt="CamLink" width="104">
  <h1>CamLink</h1>
  <p><strong>Телефон вместо веб-камеры. Экран Android на ПК.</strong></p>
  <p>Windows · iPhone · Android · OBS</p>
  <p><a href="https://github.com/WhyYouSilent/camlink/releases/latest/download/CamLink-Setup.exe"><strong>Скачать CamLink</strong></a> &nbsp;·&nbsp; <a href="https://whyyousilent.github.io/camlink/">Сайт</a> &nbsp;·&nbsp; <a href="https://github.com/WhyYouSilent/camlink/releases/latest">Последний релиз</a> &nbsp;·&nbsp; <a href="https://t.me/silentnotfound">Telegram</a></p>
</div>

---

Я сделал CamLink, чтобы не покупать отдельную веб-камеру, когда под рукой уже есть телефон. Можно подключить его к ПК через браузер, использовать как камеру в Discord и OBS или вывести экран Android в отдельное окно.

## Что умеет CamLink

| Режим | Подключение | Возможности |
| :--- | :--- | :--- |
| Камера iPhone и Android | HTTPS / WebRTC | Видеозвонки, OBS, предпросмотр и запись |
| Экран Android | USB | Просмотр и опциональное управление |
| Экран iPhone | Пока недоступен | Возможно, появится в следующих обновлениях |

В приложении есть выбор качества, поворот, зеркало, кадрирование и диагностика передачи кадров. Для собственной CamLink Camera нужна Windows 11 x64. Форматы 720p30, 1080p30 и 1080p60 доступны в поддерживаемых конфигурациях; фактический FPS зависит от телефона, сети, ПК и программы, принимающей видео.

## Как подключиться

**Камера телефона:** запусти CamLink, подключи ПК и телефон к одной доверенной сети, отсканируй свой QR-код и разреши доступ к камере в браузере.

**Экран Android:** подключи телефон по USB, разреши отладку и выбери устройство в CamLink.

Если WebRTC не соединяется, попробуй HTTPS. Это альтернативный способ подключения, а не обход сетевых ограничений или VPN.

## Установка и обновления

Скачай [CamLink-Setup.exe](https://github.com/WhyYouSilent/camlink/releases/latest/download/CamLink-Setup.exe) и запусти обычное окно установки. Для обычной установки нужен только Setup.

- Рекомендую использовать актуальный релиз. Если у тебя версия 0.15.10 или ниже, обновись вручную через установщик один раз.
- Если скачивал раннюю сборку 0.15.11, используй исправленный Setup: номер версии не менялся. Совместимость каждого следующего перехода указана в описании релиза.
- При обновлении не удаляй рабочую виртуальную камеру вручную.

[Последняя версия](https://github.com/WhyYouSilent/camlink/releases/latest) · [История версий](https://github.com/WhyYouSilent/camlink/releases) · [Исходники и лицензии AirPlay 0.15.11](airplay-source/0.15.11/README.md)

## Обратная связь

Если что-то не работает, напиши в [Issues](https://github.com/WhyYouSilent/camlink/issues): модель телефона, версию Windows, режим подключения и что пошло не так. Не отправляй личные кадры, QR-коды и приватные ссылки подключения.

Видео передаётся по локальной сети. Не отключай брандмауэр ради подключения; скачивай сборки только из официальных релизов. CamLink проверяет отдельные подписанные метаданные пакетов. Это не подпись Windows Authenticode.

---

<p align="center">by <a href="https://github.com/WhyYouSilent">WhyYouSilent</a> · <a href="https://t.me/silentnotfound">silent.exe</a></p>
