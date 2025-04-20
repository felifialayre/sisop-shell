# shell

### Búsqueda en $PATH

La principal diferencia entre la llamada al sistema execve(2) y la familia de funciones exec(3) proporcionadas por la librería estándar de C (libc) radica en cómo se manejan la ejecución de programas y los parámetros necesarios.

execve(2) es una llamada al sistema que interactúa directamente con el kernel del sistema operativo para reemplazar el proceso actual por un nuevo ejecutable. Esta función requiere que se le pase la ruta completa del ejecutable, junto con los argumentos y el entorno. Es decir, el usuario debe proporcionar explícitamente todos los detalles del entorno de ejecución, como las variables de entorno, lo cual puede hacerla menos conveniente de usar.

Por otro lado, las funciones de la familia exec(3), que son proporcionadas por la librería estándar de C, actúan como wrappers que llaman internamente a execve(2), pero simplifican el proceso al ofrecer una interfaz más amigable para el usuario. Estas funciones ofrecen varias ventajas, como la posibilidad de buscar el ejecutable en el PATH sin necesidad de especificar la ruta completa, lo que facilita la ejecución de comandos. Además, algunas de estas funciones manejan automáticamente el entorno (variables de entorno), lo que reduce la necesidad de gestionarlo manualmente.

En resumen, execve(2) es una llamada al sistema más directa y flexible, pero requiere especificar detalles como la ruta completa del ejecutable y el entorno. En cambio, las funciones de la familia exec(3) proporcionan una forma más sencilla de ejecutar programas al manejar automáticamente el PATH y el entorno, haciendo su uso más accesible para el desarrollador.



### Procesos en segundo plano

El mecanismo consiste en desarrollar un handler (manejador de señales) para detectar la finalización de procesos que corren en segundo plano, sin interferir con los procesos que se ejecutan en primer plano.

Para esto lo que tenemos que hacer es, justo antes del comienzo de la ejecución de la lógica de la shell tenemos que iniciar el ya mencionado handler asignándole su propio stack para procesos en segundo plano y con una serie de flags para, como ya mencionamos antes, evitar la interrupción no deseada de procesos que corren en primer plano cuando se quedan esperando para por ejemplo leer una pipe o cuando termina un proceso hijo de un proceso que se está ejecutando en el foreground. Este handler queda entonces esperando la señal "SIGCHLD" dejando pasar otro tipo de interrupciones.

Luego de esto la lógica sigue normalmente hasta toparse con un proceso que NO sea del tipo "BACK" (o sea que va a correrse en primer plano). Si prestamos atención nos damos cuenta del problema de que todos los procesos al terminar envían la señal "SIGCHLD" que nuestro handler está esperando. Entonces para evitar que este handler interrumpa procesos del primer plano, cuando el tipo de comando es diferente de "BACK" en la lógica de runcmd le cambiamos el grupo (PGID) para discernir los procesos que correrán en segundo plano como los que tienen mismo PGID shell (porque el comportamiento por defecto hace que procesos hijos hereden el PGID del proceso padre). De esta forma el handler en esta línea "pid = waitpid(0, &status, WNOHANG);" solo espera a los procesos que envían la señal "SIGCHLD" pero que también forman parte de su mismo grupo. De esta forma cuando este detecta la señal solamente tiene que imprimir que este proceso terminó (dado que si envió la flag es que terminó) y gracias a los flags previamente mencionados reanudar lo que está ocurriendo en el foreground.

La utilización de flags para este procedimiento es clave siendo que sin el manejo de las mismas no habría siquiera forma de saber sin un proceso terminó siendo que no hay aviso de esto de parte del OS. Si no se usan señales se corre el riesgo de que el proceso quede en modo zombie y generar una serie de problemas como podría ser el no poder avisar al usuario que el proceso en segundo plano terminó, ni liberar los recursos utilizados por este hijo o también se podría bloquear el flujo normal de la shell.

### Flujo estándar

---

### Tuberías múltiples

---

### Variables de entorno temporarias

Es necesario hacer el seteo de variables de entorno temporales una vez hecho el fork(2) ya que, de no ser así, estas variables afectarían al proceso padre (la shell), y no serían utilizadas exclusivamente durante la ejecución de un proceso hijo. Justamente lo que se busca con las variables de entorno temporales es eso; modificar el valor de una variable de entorno ya existente o crear una, y que vivan únicamente (ya sea la variable en sí o el valor que se le da) en el contexto de un nuevo proceso. Si se realizan estos seteos antes de la llamada a fork(2), estos cambios quedan en la shell, y no cumplen con el objetivo de ser temporales.

En algunos de los wrappers de la familia de funciones de exec(3) (las que finalizan con la letra e), se les puede pasar un tercer argumento (o una lista de argumentos dependiendo del caso), con nuevas variables de entorno para la ejecución de ese proceso. Supongamos, entonces, que en vez de utilizar setenv(3) por cada una de las variables, se guardan en un arreglo y se lo coloca en el tercer argumento de una de las funciones de exec(3). 


### Pseudo-variables

---

### Comandos built-in

El comando pwd sí podría implementarse como un programa externo (no built-in), ya que simplemente muestra el directorio actual, algo que un proceso hijo puede consultar sin afectar al shell. En cambio, cd no se puede implementar correctamente como un programa externo, porque necesita modificar el directorio de trabajo del shell. Cada vez que se ejecuta un comando externo, el sistema crea un nuevo proceso (hijo), y cualquier cambio de directorio que realice ese hijo no afecta al proceso padre, es decir, al shell que lo ejecutó. Por lo tanto, si cd fuera externo, el cambio de directorio ocurriría en el proceso hijo y se perdería al finalizar, quedando el shell en el mismo directorio de antes. Aunque pwd puede ser externo, muchos shells lo implementan como built-in para evitar la creación de un proceso nuevo, lo que mejora la eficiencia del sistema.

### Historial

---
