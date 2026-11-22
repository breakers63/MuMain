# Crywolf Paris: adaptacion local

Crywolf original queda separado de Curse of Crywolf. Usa la apariencia negra y
dorada actual de Paris en el panel de batalla, resultados y confirmacion de
contratos. Los cinco altares, escudo, elfas oscuras, Balgass y reloj reciben datos
del servidor; H muestra la configuracion y sus premios.

Comando GM original: /crywolf. Inicia o avanza la fase actual; durante la batalla
provoca la aparicion de Balgass y una pulsacion posterior avanza el estado.
Horarios, requisitos, oleadas y recompensas quedan en CrywolfEventDefinition.

Pruebas: 138 de logica conjunta (Crywolf, Illusion Temple, terreno) y 6 de datos.
Compilaron OpenGL, Vulkan, GameServer y Paris.EventGuide. La vista previa visual
esta en outputs/crywolf-adaptation/preview. Falta verificar una batalla en juego.

No se ha activado en produccion ni publicado este paquete en R2. La migracion
ParisCrywolfIntegration agrega solo las tablas CrywolfData y GameMapTerrainVariant;
conserva las columnas ItemTrace ya existentes. Requiere probar la migracion en una
copia de la base y actualizar los plugins antes de reiniciar produccion.
