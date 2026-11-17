# Exploracion de la planificacion de procesos en XV6

Curso: Sistemas operativos
Integrantes: Santiago Suarez (2538883) y Gabriel Popayan (2540584)
Repositorio fork: https://github.com/suaga84/xv6-riscv.git
fecha: 16 de Noviebre 2026

## Entorno

Version de Linux: Ubuntu 26.04.01 LTS (Resolute Raccoon) en WSL en Windows, kernel 6.18.58.1-microsoft-standard-WSL2
Commit inicial: fa2ddcb7ca87a77af579380a6eafd5aff163b44f

## Herramientas y versiones

riscv64-linux-gnu-gcc 15.2.0
GNU ld 2.46
QEMU 10.2.1
GNU Make 4.4.1
git 2.53.0

## Compilar y ejecutar XV6

Comando Usado: make qemu CPUS=1
"CPUS" es una variable del Makefile que esta se traduce en el parametro -smp 1 de qemu, osea una sola CPU virtual.
Evidencia XV6 operativo: imagenes del 06-linux hasta 09-linux se observa el "XV6 kernel is booting" junto a los resultados de los comandos "ls", "cat README", y "echo".
Evidencia de una sola CPU: imagen 10-linux muestra el make qemu CPUS=1

## Planificador original de XV6

XV6 usa Round Robin, aqui vemos que todos los procesos listos son iguales, no hay prioridades y el reloj reparte los turnos.
Evidencia de comportamiento: Nosotros colocamos un programa de prueba (turnos) y una linea en el Makefile solo como prueba, No es MLFQ, este programa crea 3 procesos que imprimen en bucle, la salida mostro que avanzan intercalados osea vuelta 0 de los tres, luego vuelta 1, etc. Sin que uno termine antes de que empiecen los otros

El orden dentro de una ronda no siempre fue 0,1,2. Creemos que esto depende del momento exxacto en que cae cada interrupcion del reloj. Ahi lo importante es que se alterna.

### --------
Donde se elige el siguiente proceso?
Archivo: "kernel/proc.c", función scheduler() (linea 429).
Recorre proc[] en orden y toma el primer proceso RUNNABLE, mirar imagen 17-linux, lineas 445 - 453.		

### --------
Relacion con estados y eventos (imagenes 15-linux, 16-linux y 17-linux)

Sale de la CPU, llega la interrupcion del reloj, en kernel/trap.c ("usertrap", linea 85, y "kerneltrap", linea 157) se cumple which_dev == 2 y se llama a yield() (kernel/proc.c, linea 501), que pone el proceso en RUNNABLE y llama a sched() (linea 480) que hace swtch de vuelta al planificador.
Entra a la CPU: scheduler() lo que hace es pasarlo de RUNNABLE a RUNNING, lo anota en c->proc y hace el swtch.
Otros eventos que ceden a la CPU son el sleep y el exit.

### --------
Como entra al sistema compilado (imagenes 19-linux)
En el Makefile, $k/proc.o esta en la lista OBJS (lineas 4 y 15 ). La regla $K/kernel: $(OBJS) (linea 94) enlaza todos los .o en kernel/kernel, que qemu carga con -kernel kernel/kernel. Ahi el planificador no es un modulo aparte sino que es una funcion dentro de "proc.c"

## 4 MLFQ

### Descripcion inicial
MLFQ es un sistema que ayuda a organizar los procesos por turnos. Los más cortos se tratan de despachar rapido, mientras que los más exigentes no se queden sin CPU. Entendemos que hay varias colas con distintas prioridades y que los procesos se mueven entre ellas, pero no tenemos claro cuando suben o bajan. ni que pasa con los que esperan por entrada y salida. Dudas: cuantas colas hay, cuanto dura el turno de cada una, cuando baja un proceso de cola, que es el priority boost y cada cuanto se hace, y en que cola queda un proceso que despierta despues de dormir.

### prompt 1
Actúa como tutor socrático de una pareja de estudiantes de cuarto semestre de Ingeniería
de Sistemas. Conocemos C++ y hemos comenzado a explorar XV6 para RISC-V.
Queremos identificar y justificar qué se necesitaría para incorporar MLFQ a XV6. En esta
entrega no vamos a implementarlo.
Nuestra descripción inicial del algoritmo, escrita antes de esta conversación:

MLFQ es un sistema que ayuda a organizar los procesos por turnos. Los más cortos se tratan de despachar rápido, mientras que los más exigentes no se queden sin CPU. Entendemos que hay varias colas con distintas prioridades y que los procesos se mueven entre ellas, pero no tenemos claro cuándo suben o bajan, ni qué pasa con los que esperan por entrada y salida.

Dudas: cuántas colas hay, cuánto dura el turno en cada una, cuándo baja un proceso de cola, qué es el priority boost y cada cuánto se hace, y en qué cola queda un proceso que despierta después de dormir..

Lo que averiguamos del planificador original y de su incorporación al sistema compilado:

Lo que averiguamos del planificador de XV6: está en kernel/proc.c, en la función scheduler(). Revisa la tabla de procesos en orden y escoge el primero que está RUNNABLE, sin prioridades. Vimos que el reloj (en kernel/trap.c, con which_dev == 2) llama a yield(), que devuelve la CPU al planificador. Con un programa de prueba (turnos) vimos que tres procesos se alternan, así que creemos que es Round Robin. Todavía no entendemos bien todo lo que pasa con sched() y swtch, ni qué hace sleep.

Reglas de interacción:
1. Formula una sola pregunta principal por turno y espera nuestra respuesta. No presentes
una lista completa de cambios ni una arquitectura resuelta.
2. Empieza examinando nuestra descripción de MLFQ. Ayúdanos a detectar reglas ambiguas,
ausentes o contradictorias. No sustituyas nuestra descripción por una versión terminada
ni elijas silenciosamente una variante del algoritmo.
3. Pídenos que propongamos y justifiquemos las decisiones que faltan. Después, ayúdanos a
comprobarlas con ejemplos pequeños de procesos y decisiones de planificación que nosotros
debamos resolver.
4. Guíanos para relacionar cada regla con XV6. Antes de sugerir una modificación,
pregúntanos qué comportamiento necesitamos y qué evidencia del código respalda nuestra
propuesta.
5. No supongas que tienes acceso a nuestro repositorio. Pide los fragmentos necesarios y
distingue lo observado de lo que todavía sea una hipótesis. No inventes archivos,
funciones o comportamientos de nuestra versión.
6. No entregues código de implementación, parches, una lista cerrada de archivos por
modificar ni pseudocódigo que resuelva el planificador. Revisa nuestras propuestas y
señala problemas mediante preguntas y pistas graduales. Puedes explicar conceptos previos
con ejemplos mínimos.
7. Si nos bloqueamos, reduce la dificultad de la pregunta y ofrece una pista concreta. Si
pedimos la solución directa, conserva el modo socrático.
El objetivo es que nosotros logremos:
A. Redactar una descripción revisada y coherente de la variante de MLFQ considerada.
B. Explicar qué cambios necesitaría XV6 para soportarla, indicando para cada uno su
propósito, su relación con las reglas y la evidencia del código que lo justifica.
C. Proponer escenarios para comprobar una futura implementación del algoritmo MLFQ en el
sistema operativo XV6. Pídenos que expliquemos qué procesos participarían, qué harían,
qué regla comprobaríamos y qué comportamiento esperaríamos observar. No nos entregues los
escenarios resueltos. En esta tarea solo los describiremos; no vamos a programarlos ni
ejecutarlos.
Mantén el análisis dentro del alcance de una propuesta: no necesitamos implementar MLFQ

ni construir un selector de planificadores. Ayúdanos a registrar las cuestiones que
queden pendientes de investigación.
Al finalizar, pídenos que redactemos nuestras conclusiones. Comprueba su consistencia
mediante una última pregunta aplicada a un caso concreto, sin escribir por nosotros el
reporte.
Comienza con una pregunta que permita comprobar cómo entendemos una regla de nuestra
descripción inicial de MLFQ.

### Descripcion revisada despues de la conversacion con la IA

Nosotros trabajamos con la inteligencia artificial de Gemini, con el modelo automatico que se adecua segun las necesidades
Despues de la conversacion con Gemini, nuestra idea de MLFQ quedo de la siguiente manera:
- MLFQ tiene varias colas con diferentes prioridades, su objetivo es que los procesos cortos o interactivos respondan rapido, sin dejar sin CPU a los procesos largos o los que requieran mas exigencia.
- Regla 1: siempre corre un proceso de la cola de mayor prioridad que tenga procesos listos.
- Regla 2: si hay varios procesos en la misma cola, estos se turnan.
- Regla 3: un proceso nuevo entra en la cola mas alta porque no sabemos si sera un proceso corto o largo y lo dejamos ahi porque si este proceso llega a ser corto pues se despacha de una, en cambio si llega a ser mas largo va bajando.
- Regla 4: cada proceso tiene un limite de ticks de reloj por cola. Cuando lo gasta, baja a la siguiente. Ese tiempo se acumula aunque el proceso suelte la CPU o se duerma, y solo se reinicia cuando cambia de cola. Asi nadie puede hacer trampa soltando la cpu justo antes de que se termine su turno.
- Regla 5: cada S ticks, todos los procesos suben a la cola mas alta y su contador se reinicia. Esto evita que los procesos largos se queden sin CPU y corrige el caso de un proceso interactivo que con el tiempo habria ido bajando.

Qué cambio respecto a nuestra descripcion inicial:
antes no teniamos bien claro cuando bajaba un proceso de cola, que era el boost ni que pasaba con los que duermen. Ahora entendemos que el detalle es contar el tiempo consumido en cada cola, y que el boost y la acumulacion de ticks trabajan juntos.

Que no seguimos teniendo claro?
cuantas colas hay, cuantos ticks dura cada una y cuanto vale S ya que los numeros que usamos eran solo para dar ejemplo.

### Propuesta de cambios en XV6

1. Agregar al struct proc el nivel de cola y los ticks consumidos porque ahora cada proceso debe por asi decirlo recordar en que cola esta y cuanto ha gastado, XV6 no guarda eso. (Archivo: kernel/proc.h)
2. Que scheduler() escoja un RUNNABLE de la cola mas alta en vez del primero de la tabla porque este no distingue prioridades, con colas debe preferir la mas alta. (Archivo: kernel/proc.c, scheduler())
3. Sumar un tick al proceso de ejecucion, y si llego al limite bajarlo de cola antes del yield() ya que el reloj solo llama a yield(),y Aqui es donde llega el tick (Archivo: kernel/trap.c (usertrap y kerneltrap) usando myproc())
4. Boost periodico: cada S ticks subir todos los procesos a la cola mas alta y reiniciar su contador tomando p->lock de cada uno, esto evitaria la inanicion y salva los procesos que cambiaron de comportamiento. (Archivo: kernel/trap.c, usaria la variable ticks y recorreria proc[])

### Evidencias de los cambios propuestos
En scheduler() solo se revisa p->state == RUNNABLE. En trap.c el tick del reloj (which_dev == 2) llama a yield(). clockintr() aumenta ticks. Y scheduler() y yield() usan acquire(&p->lock) antes de tocar un proceso.

### Decisiones que necesitan mas investigacion
Estas decisiones son solamente hipotesis nuestrar, no las hemos comprobado aun:
- cuantas colas y cuantos ticks por cola? (los numeros que nosotros usamos eran solo ejemplos)
- cuanto debe valer S? si es muy grande, los procesos largos esperan bastante, y si son muy pequeños el boost pierde sentido.
- Donde contar exactamente el tick? en clockintr(), en usertrap/kerneltrap o en yield()?
- como recorrer proc[] durante el boost manejando p->lock, y si hay problemas al hacerlo desde la interrupcion de reloj?
- En que cola queda un proceso que despierta despues de sleep?
- como observar en que cola esta cada proceso al probar? por ejemplo imprimiendolo desde el kernel o con una nueva llamada.

### Escenarios de comprobacion 
Escenario 1: bajar de cola por gastar CPU.
Procesos A y B 
Que hacen: A ejecuta un ciclo largo de calculo, sin dormir ni pedir E/S (parecido a nuestro programa turnos). B hace un trabajo muy corto y se duerme seguido, simulando un proceso interactivo.
Regla que se comprueba: regla 4 y tambien la 3 porque ambos empiezan desde arriba.
comportamiento esperado si esta bien implementado: ambos empiezan en la cola más alta. A, al acumular el limite de ticks de cada cola, va bajando hasta la ultima y se queda ahi. B, como usa muy poca CPU cada vez, se queda en la cola alta.

Escenario 2: el boost evita la inanicion 
Procesos: A y varios procesos cortos e interactivos (C,D,E) que se crean uno tras otro.
Que hacen: A solo calcula, sin dormir. C, D y E hacen trabajo corto y duermen seguido, asi que se mantienen en la cola alta.
regla que se comprueba: regla 5
comportamiento esperado: sin boost, A casi no correria porque siempre habria procesos en colas mas altas, con boost, cada S ticks A vuelve a la cola mas alta, corre un rato y baja otra vez, de modo que sigue avanzando. 

Escenario 3: el contador se conserva al dormir.
Procesos: un proceso P
Que hace: consume 4 de los 5 ticks de su cola y se duerme por E/S y luego despierta
regla que se comprueba: Regla 4 con acumulacion de tiempo.
Comportamiento esperado: al despertar le queda 1 tick, al usarlo baja de cola. Si en cambio quedara en la cola alta con el contador en cero, la implementacion estaria permitiendo la trampa.

Limitacion: todavia no sabemos como se podria ver en que cola esta cada proceso, tendria que definirse algun mecanismo de observacion

### Conclusiones

Cómo funciona XV6. Este usa Round Robin. En kernel/proc.c, la función scheduler() recorre la tabla proc[] y toma el primer proceso RUNNABLE, sin prioridades. El turno lo marca el reloj, en kernel/trap.c, cuando which_dev ==2, se llama a yield(), que deja al proceso RUNNABLE y vuelve al planificador. Con el programa de turnos vimos que tres procesos avanzan intercalados, y eso confirma que es Round Robin.

2. Qué habría que cambiar para MLFQ.

En struct proc (kernel/proc.h), agregar el nivel de cola y los ticks consumidos en ella, para que atienda la necesidad de que cada proceso “recuerde” su historia.

En kernel/trap.c, sumar un tick al proceso en ejecución (con myproc()) y si llegó al límite de su cola, bajarlo de nivel antes de llamar a yield().

En scheduler() (kernel/proc.c) en vez de tomar el primer RUNNABLE, escoger uno de la cola de mayor prioridad. Un priority boost periódico, usando la variable ticks, que suba a todos los procesos a la cola más alta y reinicie su contador, tomando p->lock de cada uno.

3. Decisiones que tomamos. Un proceso nuevo entra en la cola más alta. El tiempo consumido se acumula aunque el proceso suelte la CPU o se duerma, y solo se reinicia al cambiar de cola. Lo hicimos así para evitar que alguien haga trampa soltando la CPU justo antes de acabar su turno. El caso de Gemini lo confirma, que un proceso que gastó 4 de 5 ticks y se duerme, al despertar solo tiene 1 tick antes de bajar.

4. Lo que falta investigar. Cuántas colas usar, cuántos ticks dura cada cola, cuánto vale S, en qué lugar exacto contar el tick (clockintr(), usertrap/kerneltrap o yield()), cómo recorrer proc[] con sus candados durante el boost, y en qué cola queda un proceso que despierta de sleep. Todas son hipótesis nuestras que no hemos comprobado aun.

5. Cómo lo comprobaríamos. Con dos escenarios, 1. un proceso que solo calcula y debería bajar de cola al gastar sus ticks, 2. un proceso largo frente a varios procesos interactivos, donde el boost evita que el largo se quede sin cpu. Una limitación es que aún no sabemos cómo observar en qué cola está cada proceso.

6. Reflexión. Entendimos que MLFQ necesita que el kernel lleve la cuenta del consumo de cpu de cada proceso, y que el boost corrige el problema de que un proceso quede atrapado abajo. Lo que aún nos cuesta un poco es el detalle de los candados y la sincronización.

### Retroalimentacion de la IA

Gemini confirmo que nuestra respuesta al caso final era correcta (que al proceso le quedaba 1 tick) y que la acumulacion del tiempo es lo que evita que un proceso haga trampa. Tambien resumio nuestro trabajo, por ejemplo menciono el diagnostico de XV6, los cambios estructurales, las decisiones de diseño, los escenarios y las hipotesis abiertas.
Hay que decir que Gemini no nos señalo errores en ningun turno, asi que sus comentarios son mas una confirmacion que una correccion. Por eso reconocemos los limites de nuestro trabajo que son por ejemplo que no probamos nada en el codigo, los valores como 5 ticks o 3 colas fueron ejemplos, y las decisiones de la seccion 4.5 siguen sin comprobarse. 

## 5 Evidencia del aprendizaje con IA

Modelo: Gemini Automatico (se ajusta dependiendo de las necesidades)

Intercambio 1:

Gemini: si el contador se reiniciara cada vez que el proceso suelta la CPU, ¿que le pasaria a un proceso con mucha E/S? ¿En que estructura guardarian el contador?
Nosotros: 1.Pues si el contador se reinicia cada vez que suelta la CPU, entonces un proceso con mucha E/S nunca llegaría al límite y se quedaría siempre en la cola alta, eso permitiría hacer trampa porque soltaría la CPU justo antes de acabar el turno para no bajar nunca y quedarse con más CPU que los demás. pensamos que el tiempo debería acumularse en cada cola, aunque el proceso suelte la CPU, y reiniciarse solo cuando cambia de cola, aunque esto es una hipótesis que tenemos que confirmar.
2.No estamos seguros del archivo exacto, pero creemos que esa informacion se guarda en el struct proc, porque ahi están state, lock y context, que usa el scheduler(). Ahi pondriamos el nivel de cola y los ticks consumidos. Y sobre el scheduler(), pensamos que tendria que mirar tambien el nivel de cola para escoger el de mayor prioridad. No sabemos todavia donde convendria sumar los ticks. Nos das una pista porfavor?

Intercambio 2: 
Gemini: ¿en que archivo y funcion se gestiona la interrupcion de reloj?
Nosotros: Buscamos con un grep en kernel/trap.c y encontramos que la funcion clockintr() linea 167 es la que aumenta la variable ticks (ticks++, línea 171). Esa funcion se llama desde devintr() de la línea 215 cuando llega la interrupcion del reloj. Despues, usertrap y kerneltrap llaman a yield() si which_dev == 2.
creemos que ese es el lugar donde se podria sumar un tick al proceso que esta corriendo, porque es donde el sistema se entera de que paso un tiempo. 

Intercambio 3:
Gemini: ¿qué pasa con el nivel de cola y el contador en el boost, y como usarían ticks para dispararlo?
Nosotros: Con el boost, todos los procesos volverian a la cola más alta y su contador de ticks se reiniciaria para que no lleguen arriba con ticks viejos y bajen de una. Para saber cuándo, guardariamos el valor de ticks del ultimo boost y cuando avance S ticks, hariamos el siguiente. No sabemos que valor debe tener S ni cómo recorrer proc[] con sus candados.

Intercambio 4:
Gemini: si el proceso gastó 4 de 5 ticks y se duerme, ¿cuantos le quedan al despertar y por que eso frena la trampa?
Nosotros: Le quedaría 1 tick porque consumio 4 de los 5 y como el contador se conserva al dormir, cuando despierte sigue en 4 ticks. Cuando use ese ultimo tick, bajaria de cola.
Así ya no hay trampa porque si el contador se reiniciara al dormir, un proceso podria soltar la CPU justo antes de llegar al limite y quedarse en la cola alta quitandole CPU a los demas 

### Reflexion individual 

Santiago Suarez:

Que comprendi: antes de esta tarea pensaba que el sistema operativo simplemente ponia a correr los procesos pero ahora veo que hay un planificador que decide quien usa la CPU. En XV6 vimos que scheduler() recorre la tabla de procesos y toma el primero que este RUNNABLE, y que el reloj interrumpe cada cierto tiempo para obligarle al proceso a que suelte la CPU con yield(). Con el programa de turnos comprobe que tres procesos se alternan, y eso me ayudo a entender que es Round Robin. Tambien entendi la idea general del MLFQ el cual es usar varias colas, bajar de cola a quien gasta mucha CPU y subir a todos cada cierto tiempo para que nadie se quede sin correr.

Que aporte: Prepare el entorno como el WSL, herramientas, fork, tambien compile XV6 con una sola CPU, creé y ejecute el programa turnos, hice los grep sobre el codigo y subi los cambios al repositorio. Tambien resolvi unos errores de git y del token de github.

Que necesito estudiar: Todavia no tengo claro como se manejan los candados (p->lock) ni que pasa exactamente en swtch y sched(). Tampoco como escoger bien los valores de MLFQ, como por ejemplo el numero de colas, los ticks de cada una o el valor de S.

Gabriel Popayan:

Que comprendi: Entendi que MLFQ intenta resolver un problema que es que el sistema no sabe cuanto va a durar un proceso, asi que empieza dandole una mayor prioridad y lo va bajando si gasta mucha CPU. Lo que mas entendi fue el por que el tiempo debe acumularse aunque el proceso se duerma, ya que si se reiniciara, un proceso podria soltar la CPU justo antes de acabar su turno y quedarse siempre arriba lo cual seria hacer trampa. Tambien entendi para que sirve el priority boost que ayuda a evitar que los procesos largos se queden sin cpu.

Que aporte: ayude en la conversacion con Gemini, tambien a escribir las respuestas y a identificar que decisiones eran hipotesis y cuales ya estaban comprobadas con el codigo, tambien propuse los escenarios de prueba y ayude a armar las conclusiones.

Que necesito estudiar: Me falta entender mejor como se programaria todo esto dentro del kernel, en que lugar exacto convendria contar los ticks, y que pasa con un proceso que despierta de sleep, tambien me gustaria estudiar como se podria observar en que cola esta cada proceso para poder probarlo.

