#include "usart.h"    
#include "stm32f10x_usart.h"

u8  usart_buf[9600];  //用于存放串口接收到的数据
u16 usart_len=0;      //用于串口接收到的数据量
u8  usart_time=0;     //串口无数据接收的时间，用于判断串口是否接收完成
u8  usart_start=0;    //串口接收开启标志位
u8  usart_over=0;     //串口接收完成标志位
int fputc(int ch,FILE *p)       //在使用printf时系统自动条用此函数    
{    
    USART_SendData(USART2,(u8)ch);      
    while(USART_GetFlagStatus(USART2,USART_FLAG_TXE)==RESET);    
    return ch;    

}    
/*******************************************************************************  
* 函 数 名         : uart_init  
* 函数功能         : IO端口及串口1，时钟初始化函数    A9,A10    
* 输    入         : 无  
* 输    出         : 无  
*******************************************************************************/    
void uart1_init(u32 bt)    
{    
    GPIO_InitTypeDef GPIO_InitStructure;    //声明一个结构体变量，用来初始化GPIO    
    NVIC_InitTypeDef NVIC_InitStructure;     //中断结构体定义    
    USART_InitTypeDef  USART_InitStructure;   //串口结构体定义    

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA|RCC_APB2Periph_USART1|RCC_APB2Periph_AFIO,ENABLE);    

    GPIO_InitStructure.GPIO_Pin=GPIO_Pin_9;//TX    
    GPIO_InitStructure.GPIO_Speed=GPIO_Speed_50MHz;    
    GPIO_InitStructure.GPIO_Mode=GPIO_Mode_AF_PP;    
    GPIO_Init(GPIOA,&GPIO_InitStructure);    
    GPIO_InitStructure.GPIO_Pin=GPIO_Pin_10;//RX    
    GPIO_InitStructure.GPIO_Mode=GPIO_Mode_IN_FLOATING;    
    GPIO_Init(GPIOA,&GPIO_InitStructure);    


    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_1);     
    NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;     
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;     
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;     
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;     
    NVIC_Init(&NVIC_InitStructure);    


    USART_InitStructure.USART_BaudRate=bt;   //波特率设置为bt    
    USART_InitStructure.USART_WordLength=USART_WordLength_8b;    
    USART_InitStructure.USART_StopBits=USART_StopBits_1;    
    USART_InitStructure.USART_Parity=USART_Parity_No;    
    USART_InitStructure.USART_HardwareFlowControl=USART_HardwareFlowControl_None;    
    USART_InitStructure.USART_Mode=USART_Mode_Rx|USART_Mode_Tx;    
    USART_Init(USART1,&USART_InitStructure);    
    USART_Cmd(USART1, ENABLE);    
    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);//使能或者失能指定的USART中断 接收中断    
    USART_ClearFlag(USART1,USART_FLAG_TC);//清除USARTx的待处理标志位     
}    

/*******************************************************************************  
* 函 数 名         : uart1_send_char  
* 函数功能         : 串口1发送一字节        
* 输    入         : 无  
* 输    出         : 无  
*******************************************************************************/    
void uart1_send_char(u8 temp)      
{     
    USART_SendData(USART1,(u8)temp);        
    while(USART_GetFlagStatus(USART1,USART_FLAG_TXE)==RESET);          
}    

/*******************************************************************************  
* 函 数 名         : uart1_send_buff  
* 函数功能         : 串口1发送一字符串       
* 输    入         : 无  
* 输    出         : 无  
*******************************************************************************/    
void uart1_send_buff(u8 buf[],u32 len)         
{    
    u32 i;    
    for(i=0;i<len;i++)    
    uart1_send_char(buf[i]);      
}    

//中断函数
void USART1_IRQHandler(void)  
{  
    USART_ClearFlag(USART1,USART_FLAG_TC);  
    if(USART_GetITStatus(USART1,USART_IT_RXNE)!=Bit_RESET)//检查指定的USART中断发生与否  
    {    
			  usart_start=1;                                    //串口接收开始标志置一
        usart_buf[usart_len]=USART_ReceiveData(USART1);   //串口接收到的数据存放到该数组
        usart_len++;		                                  //串口接收到的数据量加一	
			  usart_time=0;                                     //串口无数据接收的时间清零
    }  
}  

