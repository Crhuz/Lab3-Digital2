#define F_CPU 16000000
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include "ADC.h"
#include "SPI.h"

uint16_t val1 = 0;
uint16_t val2 = 0;
uint8_t leds_val = 0;
uint8_t last_command = 0;
void LEDS_PORT(uint8_t mascara);
unsigned char pines[8] = {0, 1, 2, 3, 4, 5, 6, 7};

int main(void)
{
	// Desactiva UART
	UCSR0B &= ~((1 << TXEN0) | (1 << RXEN0));

	// Configura todos los pines de PORTD como salida
	DDRD |= 0xFF;
	PORTD = 0;

	// Inicializa SPI en modo esclavo
	SPI_init(SPI_SLAVE_SS, SPI_DATA_ORDER_MSB, SPI_CLOCK_IDLE_HIGH, SPI_CLOCK_FIRST_EDGE);
	SPCR0 |= (1<<SPIE);  // Habilita interrupción SPI

	// Inicializa ADC
	ADC_init();

	// Habilita interrupciones globales
	sei();

	while (1)
	{
		// Lee continuamente los potenciómetros
		val1 = ADC_read(6); // Potenciómetro 1 en A6
		val2 = ADC_read(7); // Potenciómetro 2 en A7

		// Pequeño retardo para estabilidad del ADC
		_delay_ms(100);
	}
}

// Interrupción al recibir datos por SPI
ISR(SPI0_STC_vect){
	uint8_t spiValor = SPDR0;

	// Si el maestro pide un valor
	if (spiValor == 'a') {
		SPDR0 = val1 / 4; // Envía 8 bits del ADC6 (0–255)
	}
	else if (spiValor == 'b') {
		SPDR0 = val2 / 4; // Envía 8 bits del ADC7 (0–255)
	}
	else {
		// Asume que es un número (0–255) para mostrar en LEDs
		LEDS_PORT(spiValor);
		SPDR0 = 0xFF; // Valor de relleno, opcional
	}
}

void LEDS_PORT(uint8_t mascara) {
	for(int i = 0; i < 8; i++) {
		uint8_t pin = pines[i];
		if(mascara & (1 << i)) {
			PORTD |= (1 << pin);
			} else {
			PORTD &= ~(1 << pin);
		}
	}
}
