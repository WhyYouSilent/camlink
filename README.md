<div align="center">
  <img src="mark.svg" alt="CamLink" width="96">
  <h1>CamLink</h1>
  <p>Камера и экран телефона на ПК.</p>
  <p>iPhone и Android · Windows · OBS</p>
  <p>
    <a href="https://github.com/WhyYouSilent/camlink/releases/download/v0.15.9/CamLink-Setup.exe"><strong>Скачать 0.15.9</strong></a> &nbsp;·&nbsp;
    <a href="https://github.com/WhyYouSilent/camlink/releases">Все версии</a> &nbsp;·&nbsp;
    <a href="https://github.com/WhyYouSilent/camlink/issues">Обратная связь</a>
  </p>
</div>

---

Я сделал CamLink, чтобы не покупать отдельную веб-камеру, если под рукой уже есть телефон. Запускаешь программу на ПК, сканируешь QR-код и подключаешься через браузер. Отдельное приложение на телефоне не нужно.

Сейчас добавляю ещё и просмотр экрана телефона. Android по USB уже проверен в тестовой сборке, версию с AirPlay для iPhone пока дорабатываю. Эти возможности ещё не входят в публичную 0.15.9.

## Что умеет CamLink

| Подключение | Видео |
| :--- | :--- |
| iPhone и Android по QR-коду | Настройка качества и ориентации |
| WebRTC и прямой HTTPS | Отражение, масштаб и кадрирование |
| CamLink Camera на Windows 11 | Предпросмотр, снимки и запись |
| Поддержка OBS | Статистика передачи кадров |

## Как начать

1. Скачай [CamLink-Setup.exe](https://github.com/WhyYouSilent/camlink/releases/download/v0.15.9/CamLink-Setup.exe) и запусти установщик обычным способом.
2. Подключи телефон и ПК к одной доверенной сети. Отсканируй QR-код и разреши камеру в Safari или Chrome.
3. Включи передачу видео. После настройки CamLink Camera выбери её в Discord, OBS или другой программе. Микрофон выбирается отдельно.

Собственная виртуальная камера работает на Windows 11 x64. Доступны выходные форматы 720p30, 1080p30 и 1080p60; фактическое качество и FPS зависят от телефона, сети, ПК и принимающей программы.

## Версии

| Версия | Скачать |
| :--- | :--- |
| **0.15.9** | [Установщик](https://github.com/WhyYouSilent/camlink/releases/download/v0.15.9/CamLink-Setup.exe) · [Релиз](https://github.com/WhyYouSilent/camlink/releases/tag/v0.15.9) |
| 0.15.8 beta | [Релиз](https://github.com/WhyYouSilent/camlink/releases/tag/v0.15.8) |
| 0.15.4 (OBS) | [Релиз](https://github.com/WhyYouSilent/camlink/releases/tag/v0.15.4) |

<details>
<summary>Совместимость и обновления</summary>

В 0.15.9 исправлен переход со старой 0.15.4 через обновлятор. Проверка и загрузка обновлений доступны; установка вручную. Совместимость с ранее настроенной собственной камерой подтверждена для нативного компонента 0.15.6. Если устанавливал новый компонент прямо в 0.15.8, пока оставайся на этой версии. Не удаляй камеру вручную при обновлении.

Если скачал Offline ZIP, распакуй его целиком: CamLink.exe и latest.json должны лежать рядом. Это установочный комплект, не Portable. В 0.15.4 виртуальный выход работает через OBS Virtual Camera.

</details>

<details>
<summary>Если не получается подключиться</summary>

Проверь, что телефон и ПК в одной доверенной сети, адрес подключения и сертификат. Если WebRTC не соединяется, попробуй HTTPS. VPN и настройки сети могут влиять на подключение. Не отключай брандмауэр полностью.

Скачивай сборки из Releases. Контрольные суммы находятся в SHA256.txt; подпись пакета CamLink не является подписью Windows Authenticode.

</details>

Если заметил баг или есть идея, напиши в [Issues](https://github.com/WhyYouSilent/camlink/issues). Укажи модель телефона, версию Windows и режим подключения. Не присылай приватные QR-коды, URL и личные кадры.

<p align="center">by <a href="https://github.com/WhyYouSilent">WhyYouSilent</a></p>
