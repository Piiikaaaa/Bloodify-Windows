# Bloodify para Windows

Un reproductor de Spotify pequeño y rápido, escrito en [Blood](https://blood-lang.org). Reproduce tu biblioteca de Spotify y la música de tu PC, y tiene visualizadores a pantalla completa.

**[Descargar la última versión](https://github.com/Piiikaaaa/Bloodify-Windows/releases/latest)**

![Inicio](docs/home.jpg)

> **No oficial.** Bloodify no está hecho por Spotify ni tiene relación con Spotify. Usarlo puede incumplir sus condiciones y puede dejar de funcionar cualquier día. Úsalo bajo tu responsabilidad.

## Qué necesitas

- Windows 11 en un PC x86-64 con AVX2.
- Spotify Premium para la música de Spotify. La música de tu PC suena sin cuenta.

## Instalar

1. Descarga `Bloodify-windows-x86_64.zip` de la [última versión](https://github.com/Piiikaaaa/Bloodify-Windows/releases/latest).
2. Descomprímelo entero en una carpeta donde puedas escribir, como Documentos (no en Archivos de programa).
3. Abre `Bloodify.exe`. No está firmado: si Windows avisa, pulsa **Más información** y **Ejecutar de todas formas**.
4. Pulsa **Sign in with Spotify**. El inicio de sesión se hace en tu navegador, en la página de Spotify.

## Actualizaciones

La app mira si hay una versión nueva al arrancar y cada 6 horas. Cuando la hay, sale una **flecha de descarga arriba a la derecha**: al pulsarla te pregunta si quieres **actualizar ahora** o no. Nada se descarga sin que lo aceptes. Al aceptar, comprueba que la descarga ha llegado íntegra y se reinicia. También puedes buscar en **Ajustes → Actualizaciones**, sin cerrar la app.

## Qué hace

- Tus listas, carpetas, canciones que te gustan, álbumes, artistas y pódcast
- Búsqueda, cola, aleatorio, repetir, radio de canción y letras
- Ecualizador de diez bandas y cinco visualizadores (tienen luces rápidas y parpadeantes)
- Música de carpetas: MP3, AAC y ALAC (`.m4a`), FLAC, WAV y AIFF
- Teclas multimedia, panel «Reproduciendo» de Windows y botones en la barra de tareas
- Menús File, View, Playback y Help arriba a la izquierda
- Al cerrar la ventana la música sigue: el icono junto al reloj la vuelve a abrir. Para salir, botón derecho en el icono > **Quit Bloodify**, o Ctrl+Q

![Una lista](docs/playlist.jpg)

![El visualizador](docs/visualizer.jpg)

Las capturas son de la versión original para Mac, con una biblioteca inventada.

### Si las canciones de Spotify no suenan

Spotify está cerrando a algunas cuentas la forma en que Bloodify obtiene las canciones. Si ves tu biblioteca pero no suenan, ve a **Settings › Soloist** y sigue los pasos: usa [Spotify Soloist](https://developer.spotify.com/documentation/soloist), un programa de Spotify que necesita una clave gratuita y Premium.

## Controlar desde el móvil (Spotify Connect)

Mientras Bloodify está abierto aparece en la lista de dispositivos de la app oficial de Spotify con el nombre **Bloodify**. Elígelo allí y podrás pausar, cambiar de canción, saltar a otro momento, mezclar, repetir, cambiar el volumen o poner una lista, y sonará en el PC. Los dos aparatos tienen que usar la misma cuenta. No funciona con archivos locales ni con Soloist.

## Idiomas

En **Ajustes → Idioma** puedes elegir English, Español, Français, Deutsch, Italiano o Português. La primera vez se usa el idioma de Windows. Los nombres de canciones y listas, las secciones que manda Spotify (como «Mix diario») y algunos mensajes de error poco frecuentes se ven tal como llegan.

## Jam

Pon una canción, abre la cola y pulsa **Empezar una Jam**: el enlace de invitación se copia al portapapeles y aparece con su código QR. Tus amigos lo abren o lo escanean con la app oficial de Spotify y pueden añadir canciones, que suenan en tu PC. Puedes impedir que pausen o cambien de canción, y **Finalizar** la termina. Hace falta Spotify Premium. Spotify no publica cómo funciona Jam, así que puede dejar de funcionar si lo cambia. 

**Unirse a la Jam de otra persona:** copia el enlace de invitación y vuelve a Bloodify; te preguntará si quieres unirte. También puedes pegarlo en el buscador o pulsar **Unirse con el enlace copiado** en la cola. Con **Salir** la dejas. Los enlaces completos (`open.spotify.com/socialsession/…`) son los fiables; los cortos (`spotify.link/…`) se intentan seguir.

Si algo falla, Bloodify deja un registro en `%LOCALAPPDATA%\Bloodify\bloodify.log`, que se queda en tu PC.

## Temas

En **Settings → Personalisation → Choose a theme** está el tema **StarryNight** de
[spicetify-themes](https://github.com/spicetify/spicetify-themes) (MIT), con sus siete variantes, además del original de
Bloodify. Tiene el cielo animado, con estrellas que parpadean y caen: se pinta una sola vez en una capa bajo la ventana y
lo mueve el compositor de Windows, así que la app no redibuja nada para animarlo. El modo a pantalla completa conserva
los colores originales.

## Atajos

| Teclas | Acción |
| --- | --- |
| Espacio | reproducir y pausar |
| Ctrl ← → | canción anterior y siguiente |
| ← → | 5 segundos atrás o adelante |
| Ctrl ↑ ↓ | volumen |
| Ctrl K | todas las órdenes y listas |
| Ctrl L o / | buscar |
| V / F11 | visualizador / pantalla completa |
| L Q E | letras, cola, ecualizador |
| S R M | aleatorio, repetir, silencio |
| ? | ver todos los atajos |

## Tus datos

Todo lo que guarda la app está en `%LOCALAPPDATA%\Bloodify`, con la sesión y la clave de Soloist cifradas para tu cuenta de Windows. No hay estadísticas ni rastreadores. Aparte de Spotify, la app solo consulta GitHub para las actualizaciones.

## Compilarlo

Necesitas Blood 0.0.23, `clang` y `lld-link` de LLVM, y las herramientas de C++ de Visual Studio con un Windows SDK.

    powershell -ExecutionPolicy Bypass -File app\bloodify\build.ps1

El programa queda en `out\Bloodify\Bloodify.exe`. Cada cambio de código en `main` publica una versión nueva en este repositorio; antes se prueba el actualizador.

## Créditos y licencia

Bloodify es de [awesamarth](https://github.com/awesamarth/bloodify), y su versión para Windows empezó con el trabajo de [tgorganchian](https://github.com/tgorganchian). Este repositorio añade los menús, AIFF, seguir sonando al cerrar y las actualizaciones. Licencia MIT, ver [LICENSE](LICENSE); [NOTICE](NOTICE) enumera todo lo que incluye.

Spotify es una marca de Spotify AB.
