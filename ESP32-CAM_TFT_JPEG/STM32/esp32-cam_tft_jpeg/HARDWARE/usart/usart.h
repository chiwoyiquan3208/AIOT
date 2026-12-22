#ifndef _USART_H_  
#define _USART_H_  

#include "stm32f10x.h"  
#include "stdio.h"  


/******************************************************************************* 
* 函 数 名         : fputc 
* 函数功能         : printf会调用 
* 输    入         : 无 
* 输    出         : 无 
*******************************************************************************/  
int fputc(int ch,FILE *p);  


void uart1_init(u32 bt);  
void uart1_send_char(u8 temp);  
void uart1_send_buff(u8 buf[],u32 len);  
 

extern u8 usart_time,usart_start,usart_over,usart_buf[9600];
extern u16 usart_len;
#endif

