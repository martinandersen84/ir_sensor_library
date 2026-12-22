/******************************************************************************
 *						LIBRERIA PARA LEER SENSORES IR
 * 
 * DEFINES QUE HAY QUE DECLARAR:
 * - IR_NUM_SENSORS: dice cuantos sensores estamos usando
 * - IR_LED_EMITTER_PIN: (opcional) pin para emisor IR
 * - IR_LED_EMITTER_PIN_ACTIVE: TRUE si el emisor se enciende a nivel alto, FALSE
 *				si se enciende a nivel bajo (por defecto)
 * - IR_LED_EMITTER_MODE: (opcional) modo que usa IR_sensors_read() si no se le
 *				pasa ninguno. Por defecto IR_LED_EMITTERS_ON_AND_OFF
 * 
 * Si declaramos IR_VARIABLE_TIMES podemos modificar el tiempo de encendido de
 * IR, y el tiempo de corte sean variables. Podemos cambiarlos usando las variabes
 * - IR_MAX_VALUE (int16, por defecto 2000)
 * - IR_CUT_VALUE (int16, por defecto 1000)
 * 
 * Si no declaramos IR_VARIABLE_TIMES el tiempo maximo y el tiempo de corte vienen
 * definifos por:
 * - IR_CUT_VALUE: valor de corte para detecta presencia de objeto
 * - IR_MAX_VALUE: valor maximo de lectura por sensor
 * Si los declaramos como defines, podemos ponerles el valor que queramos, sino
 * toman el valor por defecto de la libreria.
 * 
 * VARIABLES:
 * - IR_pins[]: asignar a esta variable el pin de cada sensor
 *				(IR_pins[0] = PIN_A3)
 *				Hay que rellenarlos todos ANTES de llamar a IR_sensors_read()
 * - IR_sensor_value[]: valor leido por cada sensor. Mientras mas alto mas
 *				distancia/menos reflectancia
 * - IR_sensor_state[]: un bit por cada sensor, es 1 si el valor del sensor
 *				esta por debajo de IR_CUT_VALUE
 * 
 * FUNCIONES:
 * - IR_init(): inicializa la libreria configurando el Timer1
 * - IR_sensors_read(): lee los valores de los sensores
 * - IR_emitters_on(): enciende los emisores IR
 * - IR_emitters_off(): apaga los emisores IR
 * 
 * A TENER EN CUENTA:
 * - Los pines de los sensores tienen que ser digitales (setup_adc_ports). La
 *				libreria cambia su TRIS, funciona con standard_io y con fast_io.
 *				Con fast_io el pin del emisor hay que ponerlo como salida
 * - Usa el Timer1: IR_init() lo configura y cada lectura lo pone a 0. No se puede
 *				usar a la vez para otra cosa (rf_library, servo_library...)
 * - IR_sensors_read() no vuelve hasta que pasan IR_MAX_VALUE uS
 * - La resolucion depende del numero de sensores: a 32MHz el valor va a pasos de
 *				unos 15uS por sensor con standard_io y 8uS por sensor con fast_io
 *				(8 sensores: 110uS y 60uS)
 ******************************************************************************/
#include "ir_sensors.h"

/*
 * Leemos los sensores IR
 * Mediremos lo que tarda en pasar el condensador de la entrada de HIGH a LOW
 * El consensador se descarga mas rapido cuanto mas luz recibe el sensor
 * Lo que hacemos es:
 *		- Cargar el condensador poniendo el pin como salida HIGH
 *		- Esperamos 10uS para que cargue
 *		- Ponemos el pin como entrada
 *		- Medimos cuanto tarda el pin en ponerse en LOW
 * 
 * readMode sirve para decirle si queremos que se enciendan los emisores IR:
 * - IR_LED_EMITTERS_OFF: no enciende emisores, lee los valores de luz ambiente
 * - IR_LED_EMITTERS_ON: enciende emisores y no los apaga
 * - IR_LED_EMITTERS_ON_AND_OFF: enciende los emisores solo durante la lectura
 * 
 * Mientras mas tiempo, mas lejos esta el objeto o no hay objeto
 * 
 * El valor devuelto en IR_sensor_value[i] es en uS y varia de 0 a IR_MAX_VALUE
 * 
 * La variable IR_sensor_state indica si hay objeto o no. Cada bit de la variable
 * corresponde a un sensor. El tiempo que se usa para determinar si hay objeto o no
 * es IR_CUT_VALUE. Por debajo de este valor se considera que si hay objeto, sino no
 */

void IR_sensors_read(int readMode){
int i;
long time = 0;
	
	//enciendo emisor IR
	if((readMode == IR_LED_EMITTERS_ON) || (readMode == IR_LED_EMITTERS_ON_AND_OFF)){
		IR_emitters_on();
	}
	else{
		IR_emitters_off();
	}

#if IR_LED_EMITTER_PIN != IR_LED_NO_EMITTER_PIN
	delay_us(200);	//espero a que los sensores noten el cambio de luz
#endif

	//almaceno el valor antiguo y limpio el nuevo
	IR_prev_sensor_state.Completo = IR_sensor_state.Completo;
	IR_sensor_state.Completo = 0;
	
	//configuro los pines como salida
	for(i = 0; i < IR_NUM_SENSORS; i++){
		IR_sensor_value[i] = IR_MAX_VALUE;
		output_high(IR_pins[i]);
		output_drive(IR_pins[i]);	//con fast_io output_high() no cambia el TRIS
	}

	delay_us(10);	//cargo los condensadores por 10uS

	//pongo los pines como entradas
	for(i = 0; i < IR_NUM_SENSORS; i++){
		output_float(IR_pins[i]);	//con fast_io input() no cambia el TRIS
	}

	set_timer1(0);	//pongo a 0 el timer1
	
	while(time < IR_MAX_VALUE){
		time = get_timer1();
		
		for(i = 0; i < IR_NUM_SENSORS; i++){
			if((input(IR_pins[i]) == FALSE) && (time < IR_sensor_value[i])){
				IR_sensor_value[i] = time;
				
				if(time < IR_CUT_VALUE){
					IR_sensor_state.bit[i] = TRUE;
				}
				else{
					IR_sensor_state.bit[i] = FALSE;
				}
			}
		}
	}
	
	//apago emisor IR
	if(readMode == IR_LED_EMITTERS_ON_AND_OFF){
		IR_emitters_off();
	}
}

/*
 * Enciende los LEDs emisores
 */
void IR_emitters_on(void){
#if IR_LED_EMITTER_PIN != IR_LED_NO_EMITTER_PIN
	#if IR_LED_EMITTER_PIN_ACTIVE == TRUE
		output_high(IR_LED_EMITTER_PIN);
	#else
		output_low(IR_LED_EMITTER_PIN);
	#endif
#else
	return;
#endif
}

/*
 * Apaga los LEDs emisores
 */
void IR_emitters_off(void){
#if IR_LED_EMITTER_PIN != IR_LED_NO_EMITTER_PIN
	#if IR_LED_EMITTER_PIN_ACTIVE == TRUE
		output_low(IR_LED_EMITTER_PIN);
	#else
		output_high(IR_LED_EMITTER_PIN);
	#endif
#else
	return;
#endif
}

/*
 * Inicializa la libreria
 */
void IR_init(void){
	IR_sensor_state.Completo = 0;

//timer1 config para que cada tick sea de 1uS
#if getenv("CLOCK") == 4000000
	setup_timer_1(T1_INTERNAL|T1_DIV_BY_1);
#elif getenv("CLOCK") == 8000000
	setup_timer_1(T1_INTERNAL|T1_DIV_BY_2);
#elif getenv("CLOCK") == 16000000
	setup_timer_1(T1_INTERNAL|T1_DIV_BY_4);
#elif getenv("CLOCK") == 32000000
	setup_timer_1(T1_INTERNAL|T1_DIV_BY_8);
#else
	#error La velocidad del PIC debe ser de 4, 8, 16 o 32Mhz
#endif
}