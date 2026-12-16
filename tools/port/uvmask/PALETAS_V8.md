# Paletas v8 en el taller

Abre el taller con F6 en FARM. El primer selector de PALETTE cambia la variante y restablece los ocho tintes. El segundo cambia el cálculo sin perder los tintes editados. Guardar conserva el modelo, la posición de la variante en el catálogo y el modo junto con los colores.

| Modo | Cálculo |
| --- | --- |
| Con detalles | Curvas por material, ajuste de color e índice de corrección compartido |
| Solo curvas | Curvas y ajuste de color |
| 8 tintes | Sombreado desde negro al tinte en 128 y blanco en 255 |

Los ajustes anteriores en hexadecimal mantienen los canales clásicos. Para pasarlos a v8 hay que elegir una variante y volver a ajustar los colores. Los canales son locales a cada modelo. El modo v8 incluye las marcas de la textura en su reconstrucción, sin superponer las capas clásicas de logos y zonas fijas. En línea se transmiten la posición de la paleta, el modo y los colores. Todos los equipos necesitan el mismo catálogo. Si falta una paleta, se usan los tintes clásicos.

En PALETTE puedes recorrer las variantes con X en el mando o R en el teclado. Pulsa Aplicar con el nombre vacío para guardar solo en la unidad seleccionada. Escribe un nombre para guardar además un preset reutilizable. Las paletas V8 controlan el color del visor. Su máscara delimita el brillo en combate. El tinte manual solo aparece en modo clásico.

En SETTING local y en el garaje cooperativo antes de confirmar que estás listo, X recorre el catálogo V8 del modelo y aplica cada cambio a la unidad seleccionada. El indicador muestra la posición, el nombre y los ocho tintes. La selección se guarda en paint.ini y reemplaza el color personalizado de esa unidad. Los presets con nombre se conservan. Los modelos sin V8 usan las variantes nativas.

## Armas

En ARMAS elige una posición y pulsa la muestra o escribe un color hexadecimal. Las piezas siguen los dos primeros tintes del Zoid hasta que elijas un color propio. Puedes copiarlo a todas las piezas montadas. Para volver al modo automático, pulsa Usar paleta y, si lo deseas, Copiar a todas. Guarda con Aplicar. El color queda asociado a la posición de montaje de esa unidad, incluso al cambiar la pieza o recorrer las paletas con X. Los presets con nombre también incluyen estos colores. El juego comparte los colores de las piezas con los demás jugadores de la sala.

## Generación local

Desde la raíz de ZoidsPC, con la caché estándar de VS III generada y sin personalizar, se puede ejecutar el siguiente comando.

```powershell
python -I tools/port/uvmask/compile_v8.py "$HOME/Downloads/Zoids_83_Paletas_v8.zip" ../build/paint port/tools/uv_channels/v8
```

La carpeta v8 va dentro de `_internal/uv_channels` junto al ejecutable. La especificación de PrepararPintura ya incluye ese directorio de datos. Las cachés externas seleccionadas mediante ZOIDS_PAINT_DIR y las capas locales que no coinciden con las sumas de comprobación siguen usando el flujo clásico.

El compilador expande las 33 muestras de cada curva a los 256 niveles de gris. Cada variante ocupa nueve filas de table.png. Las primeras ocho contienen las curvas RGB. La última contiene las partes positiva y negativa de la corrección en dos mitades de 256 columnas. El mapa común almacena gris, índice y canal. El alfa 128 marca píxeles con el RGB original de A. El shader reconstruye cuatro texeles antes de interpolar sus colores. Los índices nunca se interpolan.

Para pruebas locales, `A;uv8=a01,13,1` selecciona la variante 13 del Cannon Tortoise, contando desde 1 en el orden de Paletas.json. Los modos 1, 2 y 3 corresponden a las filas de la tabla anterior. Una lista de ocho colores en lugar de A conserva los tintes del usuario. Al actualizar el catálogo, conserva el orden de las variantes para mantener los ajustes guardados.
