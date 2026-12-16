# Party Finder y ajustes de Party



P abre el Buscador de Party. En Vulkan, la ventana usa el marco del Market y ofrece Mi party, Buscar y Ajustes. Buscar permite consultar las parties públicas aunque ya pertenezcas a una; para unirte a otra debes salir de la actual. Las privadas no aparecen en la búsqueda ni en la unión aleatoria. Las invitaciones normales siguen disponibles.



Mi party identifica al líder y muestra hasta cinco integrantes. Cada fila muestra el porcentaje de Vida y SD y los buffs activos. El líder puede pulsar Ceder liderazgo en la fila de otro integrante conectado. Los demás no pueden transferirlo. El nuevo líder pasa a la primera posición de la lista. Una transferencia explícita conserva la privacidad y el permiso de seguimiento elegidos, y cambia el identificador público para invalidar solicitudes anteriores. Si el líder abandona la party, la publicación se revoca hasta que el siguiente líder decida activarla.



En Ajustes se muestran la visibilidad y el permiso de seguimiento. Solo el líder puede activar o desactivar la vista pública y permitir o deshabilitar el seguimiento. Deshabilitarlo impide nuevas solicitudes y detiene los seguimientos activos al recibirse el estado del servidor. Cambiar este permiso no convierte una party privada en pública.



En Mi party, pulsa las flechas de una fila para seguir a ese integrante, o Seguir líder para seleccionar al líder directamente. Vuelve a pulsar las flechas para detener el seguimiento. Los botones junto a las barras del HUD también permiten seguir a un compañero. Cuando el compañero usa el menú M, el seguidor usa la misma entrada si cumple sus requisitos y puede pagar el Zen. Ir al líder es una acción independiente de viaje directo validado.



El seguimiento se cancela al pulsar de nuevo su botón, caminar manualmente, pulsar botón derecho en el mundo o Esc, morir, salir de la party, perder al compañero, no encontrar ruta o recibir una denegación. Al llegar a dos casillas se detiene la marcha, manteniendo el seguimiento activo.



Los recursos visuales, textos y controles están separados. Los 40 textos de Party están traducidos a los 11 idiomas disponibles: alemán, inglés, español, indonesio, japonés, polaco, portugués, ruso, tagalo, ucraniano y chino tradicional. Vulkan usa RmlUi y OpenGL conserva su presentación clásica con el mismo protocolo y reglas del servidor.



## Validación



Se compilaron ambos clientes y el servidor. Las pruebas cubren privacidad, admisión concurrente, capacidad, liderazgo, ajustes de seguimiento, costes y entrada de Move, requisitos de viaje, cancelación de movimiento y paquetes inválidos. El layout de RmlUi admite cuatro resultados por página y hasta cinco integrantes en Mi party. Las pruebas automáticas y las vistas previas no sustituyen la comprobación interactiva con dos personajes conectados.



Si el líder se desconecta, se elimina su plaza y se elige como líder a un integrante conectado, saltando las plazas reservadas de jugadores ausentes. Una party de dos conserva al integrante restante como líder. Si no queda nadie conectado, se cierra la party.



Auto Aceptar Party está desactivado inicialmente. Solo el líder puede activarlo para aceptar solicitudes directas de jugadores sin party en el mismo mapa; conserva los requisitos y cupos. No publica la party: si es privada seguirá oculta de la búsqueda y de la unión aleatoria. No afecta a las opciones existentes de MU Helper.



Buscar usa cuatro filas por página, con el arte rojo/dorado y adornos separados de los textos. Crear party está en la barra lateral cuando estás sin grupo y muestra 1/5. Si lideras un grupo privado, usa Publicar party para elegir las reglas antes de que aparezca en el buscador. El anuncio permite pedir un PIN de cuatro dígitos, limitar el acceso a miembros del mismo gremio y elegir una o varias clases. El ojo junto al PIN muestra u oculta el número que estás escribiendo. La opción Todas admite cualquier clase. Resets similares permite una diferencia máxima de 2 RR con el líder. En un servidor compatible, el líder puede cambiar estas reglas en Ajustes > Reglas de ingreso mientras la party esté publicada. Si ya tiene PIN, deja el campo vacío para conservarlo.



En Ajustes, los integrantes ven las opciones de privacidad, seguimiento y Auto Aceptar Party deshabilitadas; solo el líder puede cambiarlas. Cada party tiene su propio marco dorado; Refrescar y la paginación usan adornos separados de sus textos y controles. Sin resultados se muestra el aviso sin un recuadro vacío.



Buscar conserva los marcos dorados sobre fondo negro, sin ilustraciones interiores. El aviso de salir de la party queda separado del adorno y de la lista.



Ajustes separa las opciones del líder y las preferencias personales. Pulsa Guardar para aplicar tus cambios. El líder controla la visibilidad, el seguimiento y la aceptación de solicitudes directas. Cada integrante controla sus buffs y el bloqueo de la invocación de Dark Lord. Buffs y bloqueo son personales para la sesión conectada; al reconectar vuelven a mostrar buffs y permitir invocación. El bloqueo se comprueba durante la cuenta atrás y antes del traslado. Miembros muestra nivel, resets, vida roja y SD dorado con valores reales enviados solo a integrantes de la misma party.



Los buffs pequeños de cada integrante aparecen también encima de su barra del HUD. Mostrar buffs controla los iconos tanto en P como en el HUD. En Vulkan cada casilla usa un control estable de fila completa; los cambios rápidos esperan el intervalo del servidor sin perder el clic.

