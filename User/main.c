/***
 * Demo: LED Toggle
 * 
 * PA0	 ------> LED+
 * GND	 ------> LED-
 */
#include "py32f0xx_bsp_printf.h"
#include "py32f0xx_ll_spi.h"


#define CSN_HIGH    LL_GPIO_SetOutputPin(GPIOA, LL_GPIO_PIN_4)
#define CSN_LOW     LL_GPIO_ResetOutputPin(GPIOA, LL_GPIO_PIN_4)

static void APP_SPIConfig(void)
{
	LL_SPI_InitTypeDef SPI_InitStruct = {0};
	LL_GPIO_InitTypeDef GPIO_InitStruct = {0};

	LL_APB1_GRP2_EnableClock(LL_APB1_GRP2_PERIPH_SPI1);
	LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOA);

	// PA4	 ------> CS
  CSN_HIGH;
	LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_4, LL_GPIO_MODE_OUTPUT);

	// PA5 SCK
	GPIO_InitStruct.Pin = LL_GPIO_PIN_5;
	GPIO_InitStruct.Mode = LL_GPIO_MODE_ALTERNATE;
	GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
	GPIO_InitStruct.Pull = LL_GPIO_PULL_UP;
	GPIO_InitStruct.Alternate = LL_GPIO_AF_0;
	LL_GPIO_Init(GPIOA, &GPIO_InitStruct);

	// PA6 MISO
	GPIO_InitStruct.Pin = LL_GPIO_PIN_6;
	GPIO_InitStruct.Mode = LL_GPIO_MODE_ALTERNATE;
	GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
	GPIO_InitStruct.Alternate = LL_GPIO_AF_0;
	LL_GPIO_Init(GPIOA, &GPIO_InitStruct);

	// PA7 MOSI
	GPIO_InitStruct.Pin = LL_GPIO_PIN_7;
	GPIO_InitStruct.Mode = LL_GPIO_MODE_ALTERNATE;
	GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
	GPIO_InitStruct.Pull = LL_GPIO_PULL_UP;
	GPIO_InitStruct.Alternate = LL_GPIO_AF_0;
	LL_GPIO_Init(GPIOA, &GPIO_InitStruct);

	SPI_InitStruct.TransferDirection = LL_SPI_FULL_DUPLEX;
	SPI_InitStruct.Mode = LL_SPI_MODE_MASTER;
	SPI_InitStruct.DataWidth = LL_SPI_DATAWIDTH_8BIT;
	SPI_InitStruct.ClockPolarity = LL_SPI_POLARITY_LOW;
	SPI_InitStruct.ClockPhase = LL_SPI_PHASE_1EDGE;
	SPI_InitStruct.NSS = LL_SPI_NSS_SOFT;
	SPI_InitStruct.BaudRate = LL_SPI_BAUDRATEPRESCALER_DIV64;
	SPI_InitStruct.BitOrder = LL_SPI_MSB_FIRST;
	LL_SPI_Init(SPI1, &SPI_InitStruct);
	LL_SPI_Enable(SPI1);
}

uint8_t SPI_TxRxByte(uint8_t data)
{
  uint8_t SPITimeout = 0xFF;
  /* Check the status of Transmit buffer Empty flag */
  while (READ_BIT(SPI1->SR, SPI_SR_TXE) == RESET)
  {
    if (SPITimeout-- == 0) return 0;
  }
  LL_SPI_TransmitData8(SPI1, data);
  SPITimeout = 0xFF;
  while (READ_BIT(SPI1->SR, SPI_SR_RXNE) == RESET)
  {
    if (SPITimeout-- == 0) return 0;
  }
  // Read from RX buffer
  return LL_SPI_ReceiveData8(SPI1);
}

static void APP_SystemClockConfig(void);
static void APP_GPIOConfig(void);

#define DEBUG 1

static uint8_t DIT4096_Read(uint8_t reg_addr)
{
  uint8_t data = 0;
  CSN_LOW;
  SPI_TxRxByte(0x80 | (reg_addr & 0x3F)); /* R/W = 1, step = 0 */
  SPI_TxRxByte(0x00); // dummy cycle
  data = SPI_TxRxByte(0xff);
  CSN_HIGH;
#if DEBUG
  printf("DIT4096_Read addr = %02x, data = %02x\r\n", reg_addr, data);
#endif
  return data;
}

static void DIT4096_Write(uint8_t reg_addr, uint8_t reg_data)
{
  CSN_LOW;
  SPI_TxRxByte(0x00 | (reg_addr & 0x3F)); /* R/W = 0, step = 0 */
  SPI_TxRxByte(0x00); // dummy cycle
  SPI_TxRxByte(reg_data);
  CSN_HIGH;
#if DEBUG
  printf("DIT4096_Write addr = %02x, data = %02x\r\n", reg_addr, reg_data);
#endif
}

//#define PRO

static void DIT4096_UpdateUA(void)
{ /* 48kHz mode */
  int i;
  DIT4096_Write(0x07, 0x01); /* Disable UA transfer */
#ifdef PRO
  DIT4096_Write(0x08, 0x81); /* CHA Fs=unlocked, No emph, fs = not specified, PRO, audio */
  DIT4096_Write(0x09, 0x81); /* CHB Fs=unlocked, No emph, fs = not specified, PRO, audio */

  DIT4096_Write(0x0a, 0x01); /* Two channel mode */
  DIT4096_Write(0x0b, 0x01); /* Two channel mode */

  DIT4096_Write(0x0c, 0x00); /* 20-bit audio mode */
  DIT4096_Write(0x0d, 0x00); /* 20-bit audio mode */

  DIT4096_Write(0x14, 'F');
  DIT4096_Write(0x16, 'S');
  DIT4096_Write(0x18, '1');
  DIT4096_Write(0x1a, 'R');

  DIT4096_Write(0x15, 'F');
  DIT4096_Write(0x17, 'S');
  DIT4096_Write(0x19, '1');
  DIT4096_Write(0x1b, 'R');
#else
  DIT4096_Write(0x08, 0x04); /* COPY=1, EMPH=0 */
  DIT4096_Write(0x09, 0x04); /* COPY=1, EMPH=0 */

  DIT4096_Write(0x0a, 0x85); /* CATE=SYNTHESIZER, original */
  DIT4096_Write(0x0b, 0x85); /* CATE=SYNTHESIZER, original */

  DIT4096_Write(0x0c, 0x10); /* CHANNEL 1 */
  DIT4096_Write(0x0d, 0x20); /* CHANNEL 2 */

  DIT4096_Write(0x0e, 0x02); /* 48kHz */
  DIT4096_Write(0x0f, 0x02); /* 48kHz */
#endif

  DIT4096_Write(0x07, 0x00); /* Enable UA transfer */
  printf("Update UA done\r\n");
  
  for(i = 0; i < 64; i++)
    DIT4096_Read(i);
}

static void DIT4096_Config(void)
{
  LL_GPIO_SetOutputPin(GPIOB, LL_GPIO_PIN_3);
  LL_mDelay(10); /* De-assert RESET */
  int i;
  for(i = 0; i < 64; i++)
    DIT4096_Read(i);

  DIT4096_Write(0x03, 0x18); /* WLEN = 18bits, Right justified, rising edge, L=H */

  DIT4096_Write(0x05, 0x01); /* DON'T MASK BTI */
  DIT4096_Write(0x02, 0x06); /* POWERDOWN = FALSE, 512fs */

  LL_mDelay(10);
  DIT4096_UpdateUA();

  for(i = 0; i < 64; i++)
    DIT4096_Read(i);
}


int main(void)
{
  int bti_flag = 0;
	APP_SystemClockConfig();
	APP_GPIOConfig();

	BSP_USART_Config(115200);
	printf("DIT4096 Board\r\nClock: %ld\r\n", SystemCoreClock);
	APP_SPIConfig();
  printf("SPI Init\r\n");
	DIT4096_Config();
  printf("DIT4096 Config finished.\r\n");

	while (1)
	{
		LL_GPIO_TogglePin(GPIOA, LL_GPIO_PIN_0);
    if(bti_flag < 4) /* BTI active */
    {
      DIT4096_UpdateUA();
      bti_flag++;
    }
		printf("Heartbeat\r\n");
		LL_mDelay(500);
	}
}

static void APP_SystemClockConfig(void)
{
	LL_RCC_HSI_Enable();
	while(LL_RCC_HSI_IsReady() != 1);

	LL_RCC_SetAHBPrescaler(LL_RCC_SYSCLK_DIV_1);
	LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_HSISYS);
	while(LL_RCC_GetSysClkSource() != LL_RCC_SYS_CLKSOURCE_STATUS_HSISYS);

	LL_RCC_SetAPB1Prescaler(LL_RCC_APB1_DIV_1);
	LL_Init1msTick(8000000);
	LL_SetSystemCoreClock(8000000);
}


static void APP_GPIOConfig(void)
{
	// PA0
	LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOA);
	LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_0, LL_GPIO_MODE_OUTPUT);

  LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOB);
  LL_GPIO_ResetOutputPin(GPIOB, LL_GPIO_PIN_3);
  LL_GPIO_SetPinMode(GPIOB, LL_GPIO_PIN_3, LL_GPIO_MODE_OUTPUT);
}

void APP_ErrorHandler(void)
{
	while (1);
}

#ifdef	USE_FULL_ASSERT
/**
	* @brief	Export assert error source and line number
	*/
void assert_failed(uint8_t *file, uint32_t line)
{
	/* printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
	while (1);
}
#endif /* USE_FULL_ASSERT */

