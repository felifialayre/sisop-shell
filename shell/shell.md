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

Responder: Investigar el significado de 2>&1, explicar cómo funciona su forma general
Mostrar qué sucede con la salida de cat out.txt en el ejemplo.
Luego repetirlo, invirtiendo el orden de las redirecciones (es decir, 2>&1 >out.txt). ¿Cambió algo? Compararlo con el comportamiento en bash(1).

Cuando ponés “2>&1” en la shell, lo que estás diciendo es que el descriptor de error, o sea stderr (el número 2), se mande al mismo lugar que la salida estándar, o sea stdout (el número 1). Esto significa que tanto los errores como la salida normal van a aparecer en el mismo lado, ya sea un archivo o la terminal.
En general, cuando hacés algo como “1>out.txt 2>&1”, primero redirigís stdout al archivo out.txt y después redirigís stderr a donde esté yendo stdout, que en ese momento ya es el archivo. Entonces, todo va al mismo lugar. Ver output_normal.png en la carpeta imagenes.
Pero si lo hacés al revés, por ejemplo “2>&1 1>out.txt”, ahí pasa algo distinto. Primero redirigís stderr a donde esté stdout en ese instante (que es la terminal), y recién después cambiás stdout para que vaya al archivo. Eso quiere decir que el error sigue yendo a la terminal, mientras que la salida normal va al archivo. Ver output_invertido.png en la carpeta imagenes.
Por eso el orden importa, y mucho, porque Bash o cualquier shell interpreta las redirecciones en el orden en que las escribís, y eso cambia completamente el resultado. Si querés que todo se junte en un solo archivo, tenés que escribir primero la redirección de stdout al archivo, y después la de stderr apuntando a stdout. Si lo escribís al revés, cada uno se va para donde quiere.

### Tuberías múltiples

Responder: Investigar qué ocurre con el exit code reportado por la shell si se ejecuta un pipe
¿Cambia en algo?
¿Qué ocurre si, en un pipe, alguno de los comandos falla? Mostrar evidencia (e.g. salidas de terminal) de este comportamiento usando bash. Comparar con su implementación.

El exit code reportado por la shell al ejecutar un pipeline cambia respecto a la ejecución de un único comando. En particular, la shell únicamente expone el código de salida del último comando del pipeline. Como consecuencia, si uno de los comandos intermedios falla, dicho error no se verá reflejado en el exit code global del pipeline, a menos que el comando que falla sea precisamente el último (ver pipes.png en la carpeta imagenes). En cambio, en nuestra implementacion aunque funciona la implementacion de pipes al igual que en la shell a la hora de retornar el exit code siempre retorna 0.

### Variables de entorno temporarias

Es necesario hacer el seteo de variables de entorno temporales una vez hecho el fork(2) ya que, de no ser así, estas variables afectarían al proceso padre (la shell), y no serían utilizadas exclusivamente durante la ejecución de un proceso hijo. Justamente lo que se busca con las variables de entorno temporales es eso; modificar el valor de una variable de entorno ya existente o crear una, y que vivan únicamente (ya sea la variable en sí o el valor que se le da) en el contexto de un nuevo proceso. Si se realizan estos seteos antes de la llamada a fork(2), estos cambios quedan en la shell, y no cumplen con el objetivo de ser temporales.

En algunos de los wrappers de la familia de funciones de exec(3) (las que finalizan con la letra e), se les puede pasar un tercer argumento (o una lista de argumentos dependiendo del caso), con nuevas variables de entorno para la ejecución de ese proceso. Supongamos, entonces, que en vez de utilizar setenv(3) por cada una de las variables, se guardan en un arreglo y se lo coloca en el tercer argumento de una de las funciones de exec(3). 


### Pseudo-variables

Investigar al menos otras tres variables mágicas estándar, y describir su propósito.
Incluir un ejemplo de su uso en bash (u otra terminal similar).

$$: Nos da el PID del proceso o de un script actual.
$0: Nos da el nombre del script o proceso ejecutado.
$!: Nos da el PID del último proceso ejecutado en segundo plano.

Ver pseudo_variables.png en la carpeta imagenes.

### Comandos built-in

El comando pwd sí podría implementarse como un programa externo (no built-in), ya que simplemente muestra el directorio actual, algo que un proceso hijo puede consultar sin afectar al shell. En cambio, cd no se puede implementar correctamente como un programa externo, porque necesita modificar el directorio de trabajo del shell. Cada vez que se ejecuta un comando externo, el sistema crea un nuevo proceso (hijo), y cualquier cambio de directorio que realice ese hijo no afecta al proceso padre, es decir, al shell que lo ejecutó. Por lo tanto, si cd fuera externo, el cambio de directorio ocurriría en el proceso hijo y se perdería al finalizar, quedando el shell en el mismo directorio de antes. Aunque pwd puede ser externo, muchos shells lo implementan como built-in para evitar la creación de un proceso nuevo, lo que mejora la eficiencia del sistema.

### Historial

---
