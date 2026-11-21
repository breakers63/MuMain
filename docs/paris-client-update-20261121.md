# Actualizacion de clientes: 21 de noviembre de 2026

OpenGL y Vulkan incluyen las interfaces Paris de ingreso, instrucciones, captura,
resultados y panel de Illusion Temple. El panel puede arrastrarse y contraerse.
Los marcadores Aliados/Rivales se muestran desde la perspectiva del jugador.
Los textos de resultados se centran por columna con mayor contraste.

F12 oculta el cliente en la bandeja; pulsar su icono vuelve a mostrarlo.
OpenGL libera copias de texturas estaticas que ya estan en la GPU. Ambos clientes
limitan el trabajo en segundo plano; Vulkan omite adquisicion de imagenes cuando
la ventana esta oculta o minimizada. Esto no promete igual consumo de RAM entre
renderizadores. Sigue pendiente investigar las pausas del controlador grafico
observadas al restaurar Vulkan y las correcciones de posicion durante combate.

Publicacion R2: version 2026.11.21.1, parche ZIP de 44 archivos, 76.259.052 bytes.
Los ejecutables y simbolos de diagnostico se distribuyen fuera de este repositorio.
Ambos clientes fueron compilados; el ZIP se descargo y verifico contra su SHA256.
