#include  "enc28j60.h"
#include  "uip.h"
#include  "bsp_spi2.h"
#include "stm32l0xx_hal.h"
#include  "main.h"
static unsigned char enc28j60_bank;
static unsigned int next_pack_ptr;

#define 	ENC28J60_CSL()		HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_RESET);
#define 	ENC28J60_CSH()		HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_SET);



void enc28j60_hard_reset(void) {
    ENC28J60_RESET_ACTIVE();

    HAL_Delay(50);

    ENC28J60_RESET_IDLE();

    HAL_Delay(50);

    enc28j60_writeop(ENC28J60_SOFT_RESET, 0, ENC28J60_SOFT_RESET);

}
unsigned char enc28j60_readop(unsigned char op, unsigned char address)
{
	unsigned char dat = 0;

	ENC28J60_CSL();
	dat = op | (address & ADDR_MASK);
	BSP_SPI1SendByte(dat);
	dat = BSP_SPI1SendByte(0xFF);

	if(address & 0x80)
	{
    dat = BSP_SPI1SendByte(0xFF);
	}

	ENC28J60_CSH();

	return dat;
}



void enc28j60_writeop(unsigned char op, unsigned char address, unsigned char data)
{
	unsigned char dat = 0;
	ENC28J60_CSL();
	dat = op | (address & ADDR_MASK);
	BSP_SPI1SendByte(dat);
	dat = data;
	BSP_SPI1SendByte(dat);
	ENC28J60_CSH();
}


void enc28j60_readBuffer(unsigned char* pdata,unsigned int len)
{
  ENC28J60_CSL();
	BSP_SPI1SendByte(ENC28J60_READ_BUF_MEM);

	while(len)
	{
    len--;
    *pdata = (unsigned char)BSP_SPI1SendByte(0);
    pdata++;
	}

	ENC28J60_CSH();
}


void enc28j60_writebuf(unsigned char* pdata,unsigned int len )
{
  ENC28J60_CSL();
	BSP_SPI1SendByte(ENC28J60_WRITE_BUF_MEM);

	while(len)
	{
		len--;
		BSP_SPI1SendByte(*pdata);
		pdata++;
	}

	ENC28J60_CSH();
}


void enc28j60_setbank(unsigned char address)
{
	if((address & BANK_MASK) != enc28j60_bank)
	{
    enc28j60_writeop(ENC28J60_BIT_FIELD_CLR, ECON1, (ECON1_BSEL1|ECON1_BSEL0));
    enc28j60_writeop(ENC28J60_BIT_FIELD_SET, ECON1, (address & BANK_MASK)>>5);
    enc28j60_bank = (address & BANK_MASK);
	}
}


unsigned char enc28j60_read(unsigned char address)
{
	enc28j60_setbank(address);
	return enc28j60_readop(ENC28J60_READ_CTRL_REG, address);
}


void enc28j60_write(unsigned char address, unsigned char data)
{
	enc28j60_setbank(address);
	enc28j60_writeop(ENC28J60_WRITE_CTRL_REG, address, data);
}


void enc28j60_writephy(unsigned char address, unsigned int data)
{
	enc28j60_write(MIREGADR, address);
	enc28j60_write (MIWRL, data);
	enc28j60_write(MIWRH, data>>8);
	while( enc28j60_read(MISTAT) & MISTAT_BUSY );
}


void enc28j60_init(unsigned char* mac_addr)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};
  //GPIO_InitTypeDef GPIO_InitStructure;
  /* 打开GPIOA时钟 */
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /* enc28j60 CS @GPIOA.4 */
  GPIO_InitStruct.Pin = GPIO_PIN_12;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
  ENC28J60_CSH();
	enc28j60_writeop(ENC28J60_SOFT_RESET, 0, ENC28J60_SOFT_RESET);
	while(!(enc28j60_read(ESTAT) & ESTAT_CLKRDY));

	next_pack_ptr = RXSTART_INIT;

	enc28j60_write(ERXSTL, RXSTART_INIT & 0xFF);
	enc28j60_write(ERXSTH, RXSTART_INIT >> 8);

	enc28j60_write(ERXRDPTL, RXSTART_INIT&0xFF);
	enc28j60_write(ERXRDPTH, RXSTART_INIT>>8);

	enc28j60_write(ERXNDL, RXSTOP_INIT&0xFF);
	enc28j60_write(ERXNDH, RXSTOP_INIT>>8);

	enc28j60_write(ETXSTL, TXSTART_INIT&0xFF);
	enc28j60_write(ETXSTH, TXSTART_INIT>>8);
	enc28j60_write(ETXNDL, TXSTOP_INIT&0xFF);
	enc28j60_write(ETXNDH, TXSTOP_INIT>>8);

	enc28j60_write(ERXFCON, ERXFCON_UCEN|ERXFCON_CRCEN|ERXFCON_PMEN);
	enc28j60_write(EPMM0, 0x3f);
	enc28j60_write(EPMM1, 0x30);
	enc28j60_write(EPMCSL, 0xf9);
	enc28j60_write(EPMCSH, 0xf7);

	enc28j60_write(MACON1, MACON1_MARXEN|MACON1_TXPAUS|MACON1_RXPAUS);

	enc28j60_write(MACON2, 0x00);

	enc28j60_writeop(ENC28J60_BIT_FIELD_SET, MACON3, MACON3_PADCFG0|MACON3_TXCRCEN|MACON3_FRMLNEN|MACON3_FULDPX);


	enc28j60_write(MAIPGL, 0x12);
	enc28j60_write(MAIPGH, 0x0C);
	enc28j60_write(MABBIPG, 0x15);

	enc28j60_write(MAMXFLL, MAX_FRAMELEN & 0xFF);
	enc28j60_write(MAMXFLH, MAX_FRAMELEN >> 8);

	enc28j60_write(MAADR5, mac_addr[0]);
	enc28j60_write(MAADR4, mac_addr[1]);
	enc28j60_write(MAADR3, mac_addr[2]);
	enc28j60_write(MAADR2, mac_addr[3]);
	enc28j60_write(MAADR1, mac_addr[4]);
	enc28j60_write(MAADR0, mac_addr[5]);

	enc28j60_writephy(PHCON1, PHCON1_PDPXMD);

  enc28j60_writephy(PHLCON,0x0476);

	enc28j60_writephy(PHCON2, PHCON2_HDLDIS);

	enc28j60_setbank(ECON1);

	enc28j60_writeop(ENC28J60_BIT_FIELD_SET, EIE, EIE_INTIE|EIE_PKTIE|EIE_RXERIE);

	enc28j60_writeop(ENC28J60_BIT_FIELD_SET, ECON1, ECON1_RXEN);

}


void enc28j60_packet_send(unsigned char* packet,unsigned int len )
{

	while((enc28j60_read(ECON1) & ECON1_TXRTS)!= 0);

	enc28j60_write(EWRPTL, TXSTART_INIT & 0xFF);
	enc28j60_write(EWRPTH, TXSTART_INIT >> 8);

	enc28j60_write(ETXNDL, (TXSTART_INIT + len) & 0xFF);
	enc28j60_write(ETXNDH, (TXSTART_INIT + len) >>8);

	enc28j60_writeop(ENC28J60_WRITE_BUF_MEM, 0, 0x00);

	enc28j60_writebuf( packet,len );

	enc28j60_writeop(ENC28J60_BIT_FIELD_SET, ECON1, ECON1_TXRTS);

	if( (enc28j60_read(EIR) & EIR_TXERIF) )
	{
		enc28j60_setbank(ECON1);
    enc28j60_writeop(ENC28J60_BIT_FIELD_CLR, ECON1, ECON1_TXRTS);
  }
}


unsigned int enc28j60_packet_receive(unsigned char* packet,unsigned int maxlen )
{
	unsigned int rxstat;
	unsigned int len;

	if( enc28j60_read(EPKTCNT) == 0 )
	{
		return(0);
  }

	enc28j60_write(ERDPTL, (next_pack_ptr));
	enc28j60_write(ERDPTH, (next_pack_ptr)>>8);


	next_pack_ptr  = enc28j60_readop(ENC28J60_READ_BUF_MEM, 0);
	next_pack_ptr |= enc28j60_readop(ENC28J60_READ_BUF_MEM, 0)<<8;

	len  = enc28j60_readop(ENC28J60_READ_BUF_MEM, 0);
	len |= enc28j60_readop(ENC28J60_READ_BUF_MEM, 0)<<8;

  len-= 4;

	rxstat  = enc28j60_readop(ENC28J60_READ_BUF_MEM, 0);
	rxstat |= enc28j60_readop(ENC28J60_READ_BUF_MEM, 0) << 8;

  if (len > maxlen-1)
	{
    len = maxlen-1;
  }

  if ((rxstat & 0x80)==0)
	{
	   len=0;
	}
	else
	{
    enc28j60_readBuffer( packet,len );
  }

	enc28j60_write(ERXRDPTL, (next_pack_ptr));
	enc28j60_write(ERXRDPTH, (next_pack_ptr)>>8);

	enc28j60_writeop(ENC28J60_BIT_FIELD_SET, ECON2, ECON2_PKTDEC);

	return(len);
}
