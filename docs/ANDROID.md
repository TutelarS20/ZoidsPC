# ZoidsPC para Android arm64

Desde la raíz del worktree en Windows, con Python 3.10+, CMake, Ninja, tar y curl disponibles.
Usa las mismas dependencias fuente de PC en el directorio de dependencias, incluido
glslang 16.6.0 para Windows. Se necesitan JDK 21, SDK con plataforma 36, build-tools
36.0.0, platform-tools y NDK 28.2.13676358 ya instalados y con sus licencias resueltas.

## APK pública

Instala la APK ARM64 en Android 13 o posterior con Vulkan 1.3. El paquete de
distribución usa org.zoidspc.app.mobile y tiene almacenamiento independiente
de la versión de desarrollo. Conserva ambas instalaciones si usas las dos.
La versión pública no incluye capas personales de pintura. El taller requiere
una caché v6 preparada en PC dentro de la carpeta externa de la app en
Android/data/org.zoidspc.app.mobile/files/paint, incluido el archivo .ready-v6.

## Compilar e instalar

    python tools/port/android_build.py
    python tools/port/android_build.py --install
    python tools/port/android_build.py --deps ../../deps --sdk ../../deps/android-sdk --jdk ../../deps/jdk-21.0.13.1+2 --install --serial SERIAL

Para distribución, define ZOIDS_KEYSTORE con la ruta del almacén de firma y
ZOIDS_STORE_PASS con su contraseña. Usa un almacén con una sola clave y la
misma contraseña para la clave. Conserva esta firma para futuras actualizaciones.

    python tools/port/android_build.py --release --build ../build-android-release

Con --release se desactiva el menú de depuración y se excluyen las capas de
pintura. Añade --spanish RUTA/es.ini para incluir el catálogo de las campañas
en español. Las compilaciones siguientes sin --release son de desarrollo.

El primer comando compila y verifica. Los demás también instalan la variante debug
con adb install -r. Se admiten ZOIDS_DEPS_DIR, ANDROID_HOME y JAVA_HOME. Sin variables,
se busca ../../deps con android-sdk y jdk-21.0.13.1+2. La opción --build cambia
../build-android-arm64. La salida es android/build/outputs/apk/debug/ZoidsPC-debug.apk.

El script descarga SDL 3.4.20 y Gradle 8.13 si faltan, valida los SHA-256 fijados
y usa deps/gradle-home y deps/android-user para el caché y la clave de depuración.
Gradle solo usa google() y mavenCentral(). La descarga de componentes del SDK está
desactivada. [AGP 8.13.2](https://developer.android.com/build/releases/agp-8-13-0-release-notes)
admite compileSdk 36 y requiere Gradle 8.13. Las clases Java y la biblioteca SDL
se instalan juntas desde el mismo código fuente. El APK incluye la licencia de SDL.

La compilación nativa es Release con menú de depuración y símbolos ocultos, API 33,
Vulkan 1.3 y una sola libc++_shared.so. La aplicación se firma en modo debug.
Se verifican la firma, la alineación ZIP y ELF de 16 KB, ABI, dependencias,
exportaciones de libmain y el inventario de recursos.

## Datos y pruebas

Al abrir la aplicación, toca **Importar disco** y elige una imagen propia
ISO, GCM o CISO de VS III (GZVJ). Reserva 4,8 GB libres durante la importación.
El selector de Android da acceso al archivo elegido. La aplicación lo copia
temporalmente, extrae y convierte los datos en el teléfono y habilita **Jugar**.
Para activar la campaña adicional, importa Battle Legends (GZSE) o VS II de Japón
(GZSJ) del mismo modo y abre **Mission Mode**. Convierte RVZ y NKit a ISO antes
de importar. Las carpetas existentes se conservan.

VS III acepta la imagen japonesa original. **Auto** y **English** usan el catálogo
de Jumar Macato para diálogos, decisiones, objetivos, tutoriales, nombres y fichas.
**Español** conserva las traducciones disponibles y usa inglés para los textos
pendientes. **Japonés** desactiva este catálogo. Las imágenes con texto incrustado
pueden seguir en japonés. Los discos con el guion ya traducido conservan ese guion.
La campaña de Battle Legends usa sus propios textos.

En **FARM → SETTING → Paint Workshop**, cambia de modelo o paleta con las flechas.
Selecciona una de las ocho muestras y arrastra los controles RGB. **Aplicar** guarda
los cambios locales. Visor y armas dependen del modelo y de la paleta.
La APK debug personal incluye las capas preparadas al compilar. El script usa
Python con Pillow y los datos locales de VS III en `../../data-vs3`, o acepta
`--paint-dir ../build/paint` para usar una caché v6 ya preparada. No redistribuyas
la APK personal con los recursos derivados de tus discos.

Para diagnóstico con adb se puede abrir el launcher o iniciar SDL directamente.

    adb devices -l
    adb shell am start -W -n org.zoidspc.app/.LauncherActivity
    adb shell am start -S -W -n org.zoidspc.app/.MainActivity --es args "--headless,--direct"
    adb shell am start -S -W -n org.zoidspc.app/.MainActivity
    adb logcat -s ZoidsPC SDL
    adb exec-out run-as org.zoidspc.app cat files/game.log

El extra args admite --direct, --headless y --skip-movies en debug. Release lo ignora.
Guarda el registro antes del siguiente arranque. La app extrae la interfaz, la escena y las capas de pintura a un
directorio interno por versión de instalación y lo publica mediante renombrado atómico.
El archivo de configuración, save-vs3 y portraits permanecen en files. Generar retratos
puede tardar en el primer arranque. Desinstalar la aplicación puede eliminar tanto los
archivos internos como los datos externos de la app.


## Entrada táctil

En FARM, **MENU OFF** oculta el HUD. Un toque en cualquier punto lo recupera
incluso cuando el aviso ya desapareció. Toca **DETAIL** para fijar la ficha y
vuelve a tocar para cerrarla. También puedes mantener pulsado **DETAIL** y
soltar para volver.

En los menús, toca una opción para seleccionarla y vuelve a tocar para confirmar
si requiere selección previa. Desliza para navegar. Un toque con dos dedos vuelve
atrás. Mantén un dedo para START. Desliza con dos dedos a izquierda o derecha
para L/R, arriba o abajo para X/Y y mantén dos dedos para Z. Algunas pantallas
clásicas dependen de estos gestos. El mando físico sigue habilitado.
Los controles virtuales se muestran con el HUD de batalla activa, fuera de pausa.

## Rendimiento y diagnóstico

Android transforma e ilumina la geometría en CPU. Con el modo de vértices
de escritorio, el Adreno 725 perdía el escenario. Vulkan sigue dibujando la escena.
Para nubes de 2048 × 1024 se actualiza una de 16 fases por cuadro. La resolución
se conserva y la imagen completa tarda más en renovarse.

Para medir cada pasada de GPU en debug, con la aplicación cerrada, usa

    adb shell am start -W -a android.intent.action.MAIN --ez gpu_profile true --es args "--direct,--skip-movies" -n org.zoidspc.app/.MainActivity

En files/game.log, gpu-prof informa los tiempos medios por pasada en milisegundos.
El perfilador puede reducir los FPS. Para medir fluidez usa los cuadros nuevos
por segundo de vulkan pacing tras la carga. Las presentaciones incluyen repeticiones.
Las líneas audio: DMA indican el mínimo antes de reponer el audio y las veces
que la cola estaba vacía. La primera consulta puede encontrarla aún sin inicializar.

## Perfil ANDROID 60

En CONFIG > GRAPHICS > GRAPHICS PRESET, elige ANDROID 60 y pulsa Save & Back.
El perfil conserva el cielo de Planet Zi, las luces locales, el brillo emisivo
de Ultra y el bloom. Usa nubes en Low y desactiva sombras, reflejos dinámicos,
GTAO, SSGI, niebla volumétrica y rayos solares. Mientras esté activo, el mundo
usa escala 0,8 y la interfaz 1,5. Al cambiar de perfil se recuperan las escalas
configuradas. El juego reconoce el perfil por la combinación de ajustes.

En la primera batalla de Zoids Battle con Adreno 725, el motor registró
59,7 a 60,0 cuadros nuevos por segundo en los primeros tres intervalos completos
tras la carga, sin el perfilador de GPU. El objetivo de 60 FPS depende de la
escena y del dispositivo.

## Navegación táctil

El menú principal conserva la columna de PC a la derecha. Toca cualquier punto
de la fila para abrir una opción. En los submenús puedes tocar el icono o el texto.
La flecha vuelve al nivel anterior. Al salir de CONFIG se guardan los
ajustes. En DISPLAY, la opción HUD PALETTE cambia también los colores del menú
móvil. Usa las flechas del encabezado para pasar de página.

En BATTLE ENTRY, toca un piloto para ver la lista o CONTINUAR para abrir la
confirmación del equipo. En FARM toca el icono o la barra de una categoría para abrirla.
ENTRY y CHANGE permiten cambiar el equipo. En SYSTEM toca primero para seleccionar
y luego para confirmar las operaciones de partida.
En SETTING toca el nombre de la categoría. En listas clásicas, toca para situar
el cursor y vuelve a tocar para confirmar. Las flechas y los deslizamientos
permiten recorrer opciones. Dos dedos sobre la pantalla equivalen a volver.
Para evitar acciones involuntarias, comprueba la selección antes de confirmar
guardado, carga, reinicio o salida. El mando sigue disponible durante el juego.
