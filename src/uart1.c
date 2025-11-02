#include "sys.h"
#include "uart1.h"
#include "string.h"

UART_HandleTypeDef uart1_handle; /* UART1 句柄 (实际使用 USART3) */

uint8_t uart1_rx_buf[UART1_RX_BUF_SIZE]; /* 接收缓冲区 */
uint16_t uart1_rx_len = 0;               /* 接收计数 */
volatile uint8_t uart1_data_ready = 0;   /* 接收完成标志 (由 ISR 设置，主循环清理) */

/**
 * @brief       重定向printf的底层输出函数
 * @note        printf函数最终会通过调用__io_putchar输出字符串到串口
 */
int __io_putchar(int ch)
{
    uint8_t c = (uint8_t)ch;
    /* 使用 HAL 发送，线程/上下文在主循环中安全 */
    HAL_UART_Transmit(&uart1_handle, &c, 1, HAL_MAX_DELAY);
    return ch;
}

/**
 * @brief       重定义fputc函数（保留用于兼容性）
 * @note        printf函数最终会通过调用fputc输出字符串到串口
 */
int fputc(int ch, FILE *f)
{
    (void)f;
    return __io_putchar(ch);
}

/**
 * @brief       串口1初始化函数
 * @param       baudrate: 波特率, 根据自己需要设置波特率值
 * @retval      无
 */
void uart1_init(uint32_t baudrate)
{
    /*UART1 初始化设置*/
    uart1_handle.Instance = USART3;                    /* USART2 */
    uart1_handle.Init.BaudRate = baudrate;             /* 波特率 */
    uart1_handle.Init.WordLength = UART_WORDLENGTH_8B; /* 字长为8位数据格式 */
    uart1_handle.Init.StopBits = UART_STOPBITS_1;      /* 一个停止位 */
    uart1_handle.Init.Parity = UART_PARITY_NONE;       /* 无奇偶校验位 */
    uart1_handle.Init.HwFlowCtl = UART_HWCONTROL_NONE; /* 无硬件流控 */
    uart1_handle.Init.Mode = UART_MODE_TX_RX;          /* 收发模式 */
    HAL_UART_Init(&uart1_handle);                      /* HAL_UART_Init()会使能UART1 */
}

/**
 * @brief       UART底层初始化函数
 * @param       huart: UART句柄类型指针
 * @note        此函数会被HAL_UART_Init()调用
 *              完成时钟使能，引脚配置，中断配置
 * @retval      无
 */
void HAL_UART_MspInit(UART_HandleTypeDef *huart)
{
    GPIO_InitTypeDef gpio_init_struct;

    if (huart->Instance == USART3) /* 使用 USART3 (PB10 TX, PB11 RX) */
    {
        __HAL_RCC_GPIOB_CLK_ENABLE();  /* 使能串口TX脚时钟 */
        __HAL_RCC_USART3_CLK_ENABLE(); /* 使能 USART3 时钟 */

        /* TX: PB10 - AF PushPull */
        gpio_init_struct.Pin = GPIO_PIN_10;
        gpio_init_struct.Mode = GPIO_MODE_AF_PP; /* 复用推挽输出 */
        gpio_init_struct.Pull = GPIO_PULLUP;
        gpio_init_struct.Speed = GPIO_SPEED_FREQ_HIGH;
        HAL_GPIO_Init(GPIOB, &gpio_init_struct);

        /* RX: PB11 - Input */
        gpio_init_struct.Pin = GPIO_PIN_11;
        gpio_init_struct.Mode = GPIO_MODE_INPUT; /* 输入模式 */
        gpio_init_struct.Pull = GPIO_PULLUP;
        HAL_GPIO_Init(GPIOB, &gpio_init_struct);

        /* 配置 NVIC：先设置优先级再使能 */
        HAL_NVIC_SetPriority(USART3_IRQn, 3, 3);
        HAL_NVIC_EnableIRQ(USART3_IRQn);

        /* 使能接收中断和空闲中断 */
        __HAL_UART_ENABLE_IT(huart, UART_IT_RXNE);
        __HAL_UART_ENABLE_IT(huart, UART_IT_IDLE);
    }
}

/**
 * @brief       UART1接收缓冲区清除
 * @param       无
 * @retval      无
 */
void uart1_rx_clear(void)
{
    memset(uart1_rx_buf, 0, sizeof(uart1_rx_buf)); /* 清空接收缓冲区 */
    uart1_rx_len = 0;                              /* 接收计数器清零 */
}

/**
 * @brief       串口1中断服务函数
 * @note        在此使用接收中断及空闲中断，实现不定长数据收发
 * @param       无
 * @retval      无
 */
void USART3_IRQHandler(void)
{
    /* NOTE: 不要在 ISR 中做阻塞/打印操作。ISR 只负责接收数据并设置就绪标志，
       主循环读取并处理缓冲区。 */
    uint8_t data;

    /* RXNE: 数据寄存器非空，读取一个字节 */
    if (__HAL_UART_GET_FLAG(&uart1_handle, UART_FLAG_RXNE) != RESET)
    {
        /* 直接读取 DR 寄存器，以最小延迟获取数据 */
        data = (uint8_t)(uart1_handle.Instance->DR & 0xFF);
        if (uart1_rx_len < sizeof(uart1_rx_buf))
        {
            uart1_rx_buf[uart1_rx_len++] = data;
        }
        else
        {
            /* 缓冲区溢出，重置计数（或可选择丢弃或覆盖） */
            uart1_rx_len = 0;
        }
    }

    /* IDLE: 线路空闲，表示一帧接收完成（常用于不定长协议） */
    if (__HAL_UART_GET_FLAG(&uart1_handle, UART_FLAG_IDLE) != RESET)
    {
        /* 清除 IDLE 标志：读取 SR 然后 DR（宏封装） */
        __HAL_UART_CLEAR_IDLEFLAG(&uart1_handle);
        /* 标记数据已就绪，由主循环处理 */
        uart1_data_ready = 1;
    }
}