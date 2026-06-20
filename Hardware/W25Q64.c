#include "stm32f10x.h"                  // Device header
#include "MySPI.h"
#include "W25Q64_Ins.h"

uint32_t write_addr = 4096;                                    //当前写入地址，从扇区1开始

/**
  * 函    数：写write_addr到扇区0（断电恢复用）
  */
static void Storage_WriteAddr(void)
{
    uint8_t buf[4];
    buf[0] = write_addr >> 24;                                    //地址最高字节
    buf[1] = (write_addr >> 16) & 0xFF;
    buf[2] = (write_addr >> 8) & 0xFF;
    buf[3] = write_addr & 0xFF;                                   //地址最低字节

    W25Q64_SectorErase(0);                                        //擦除扇区0
    W25Q64_PageProgram(0, buf, 4);                                //写入4字节地址
}

/**
  * 函    数：存储初始化，从扇区0恢复write_addr
  */
void Storage_Init(void)
{
    uint8_t buf[4];

    W25Q64_ReadData(0, buf, 4);                                   //从扇区0读4字节

    write_addr = (buf[0] << 24) | (buf[1] << 16) | (buf[2] << 8) | buf[3];  //拼回write_addr

    /*校验：地址不在有效范围则从扇区1开始*/
    if (write_addr < 4096 || write_addr >= 8 * 1024 * 1024)
    {
        write_addr = 4096;                                        //无效地址，回初始值
        Storage_WriteAddr();                                      //写入扇区0
    }
}

/**
  * 函    数：W25Q64初始化
  * 参    数：无
  * 返 回 值：无
  */
void W25Q64_Init(void)
{
	MySPI_Init();					//先初始化底层的SPI
	Storage_Init();					//从Flash恢复写入地址
}

/**
  * 函    数：W25Q64读取ID号
  * 参    数：MID 工厂ID，使用输出参数的形式返回
  * 参    数：DID 设备ID，使用输出参数的形式返回
  * 返 回 值：无
  */
void W25Q64_ReadID(uint8_t *MID, uint16_t *DID)
{
	MySPI_Start();								//SPI起始
	MySPI_SwapByte(W25Q64_JEDEC_ID);			//交换发送读取ID的指令
	*MID = MySPI_SwapByte(W25Q64_DUMMY_BYTE);	//交换接收MID，通过输出参数返回
	*DID = MySPI_SwapByte(W25Q64_DUMMY_BYTE);	//交换接收DID高8位
	*DID <<= 8;									//高8位移到高位
	*DID |= MySPI_SwapByte(W25Q64_DUMMY_BYTE);	//或上交换接收DID的低8位，通过输出参数返回
	MySPI_Stop();								//SPI终止
}

/**
  * 函    数：W25Q64写使能
  * 参    数：无
  * 返 回 值：无
  */
void W25Q64_WriteEnable(void)
{
	MySPI_Start();								//SPI起始
	MySPI_SwapByte(W25Q64_WRITE_ENABLE);		//交换发送写使能的指令
	MySPI_Stop();								//SPI终止
}

/**
  * 函    数：W25Q64等待忙
  * 参    数：无
  * 返 回 值：无
  */
void W25Q64_WaitBusy(void)
{
	uint32_t Timeout;
	MySPI_Start();								//SPI起始
	MySPI_SwapByte(W25Q64_READ_STATUS_REGISTER_1);				//交换发送读状态寄存器1的指令
	Timeout = 100000;							//给定超时计数时间
	while ((MySPI_SwapByte(W25Q64_DUMMY_BYTE) & 0x01) == 0x01)	//循环等待忙标志位
	{
		Timeout --;								//等待时，计数值自减
		if (Timeout == 0)						//自减到0后，等待超时
		{
			/*超时的错误处理代码，可以添加到此处*/
			break;								//跳出等待，不等了
		}
	}
	MySPI_Stop();								//SPI终止
}

/**
  * 函    数：W25Q64页编程
  * 参    数：Address 页编程的起始地址，范围：0x000000~0x7FFFFF
  * 参    数：DataArray	用于写入数据的数组
  * 参    数：Count 要写入数据的数量，范围：0~256
  * 返 回 值：无
  * 注意事项：写入的地址范围不能跨页
  */
void W25Q64_PageProgram(uint32_t Address, uint8_t *DataArray, uint16_t Count)
{
	uint16_t i;
	
	W25Q64_WriteEnable();						//写使能
	
	MySPI_Start();								//SPI起始
	MySPI_SwapByte(W25Q64_PAGE_PROGRAM);		//交换发送页编程的指令
	MySPI_SwapByte(Address >> 16);				//交换发送地址23~16位
	MySPI_SwapByte(Address >> 8);				//交换发送地址15~8位
	MySPI_SwapByte(Address);					//交换发送地址7~0位
	for (i = 0; i < Count; i ++)				//循环Count次
	{
		MySPI_SwapByte(DataArray[i]);			//依次在起始地址后写入数据
	}
	MySPI_Stop();								//SPI终止
	
	W25Q64_WaitBusy();							//等待忙
}

/**
  * 函    数：W25Q64扇区擦除（4KB）
  * 参    数：Address 指定扇区的地址，范围：0x000000~0x7FFFFF
  * 返 回 值：无
  */
void W25Q64_SectorErase(uint32_t Address)
{
	W25Q64_WriteEnable();						//写使能
	
	MySPI_Start();								//SPI起始
	MySPI_SwapByte(W25Q64_SECTOR_ERASE_4KB);	//交换发送扇区擦除的指令
	MySPI_SwapByte(Address >> 16);				//交换发送地址23~16位
	MySPI_SwapByte(Address >> 8);				//交换发送地址15~8位
	MySPI_SwapByte(Address);					//交换发送地址7~0位
	MySPI_Stop();								//SPI终止
	
	W25Q64_WaitBusy();							//等待忙
}

/**
  * 函    数：W25Q64读取数据
  * 参    数：Address 读取数据的起始地址，范围：0x000000~0x7FFFFF
  * 参    数：DataArray 用于接收读取数据的数组，通过输出参数返回
  * 参    数：Count 要读取数据的数量，范围：0~0x800000
  * 返 回 值：无
  */
void W25Q64_ReadData(uint32_t Address, uint8_t *DataArray, uint32_t Count)
{
	uint32_t i;
	MySPI_Start();								//SPI起始
	MySPI_SwapByte(W25Q64_READ_DATA);			//交换发送读取数据的指令
	MySPI_SwapByte(Address >> 16);				//交换发送地址23~16位
	MySPI_SwapByte(Address >> 8);				//交换发送地址15~8位
	MySPI_SwapByte(Address);					//交换发送地址7~0位
	for (i = 0; i < Count; i ++)				//循环Count次
	{
		DataArray[i] = MySPI_SwapByte(W25Q64_DUMMY_BYTE);	//依次在起始地址后读取数据
	}
	MySPI_Stop();								//SPI终止
}

/*写入传感器数据*/
void Storage_Save(int16_t temp, uint16_t humi, uint16_t dist, uint8_t month, uint8_t day, uint8_t hour, uint8_t minute)
{
    uint8_t buf[10];
    buf[0] = temp >> 8;                                             //温度高字节
    buf[1] = temp & 0xFF;                                           //温度低字节
    buf[2] = humi >> 8;                                             //湿度高字节
    buf[3] = humi & 0xFF;                                           //湿度低字节
    buf[4] = dist >> 8;                                             //距离高字节
    buf[5] = dist & 0xFF;                                           //距离低字节
    buf[6] = month;                                                 //时间最高字节
    buf[7] = day;
    buf[8] = hour;
    buf[9] = minute;                                               //时间最低字节

    if (write_addr % 4096 == 0)                                     //走到扇区首地址，先擦除
    {
        W25Q64_SectorErase(write_addr);                             //擦除4KB扇区
    }

    W25Q64_PageProgram(write_addr, buf, 10);                       //写入10字节

    write_addr += 10;                                               //地址下移
    if (write_addr >= 8 * 1024 * 1024)                              //超过8MB回卷
        write_addr = 4096;                                          //回到扇区1

    Storage_WriteAddr();                                            //把新地址写入扇区0，断电可恢复
}

/*读取传感器数据*/
void Storage_Read(uint8_t n)
{
    uint8_t buf[10];
    uint32_t addr;
    int16_t  temp;
    uint16_t humi, dist;
    uint8_t month; 
    uint8_t day;
    uint8_t hour;
    uint8_t minute;
    uint8_t i;

    if (n > 20) n = 20;                                             //最多读20条

    for (i = 0; i < n; i++)
    {
        addr = write_addr - (n - i) * 10;                           //从旧到新排列
        if (addr < 4096) addr = 8 * 1024 * 1024 - 10;               //越界回卷（简化处理）

        W25Q64_ReadData(addr, buf, 10);                             //读10字节

        temp    = (int16_t)((buf[0] << 8) | buf[1]);               //温度
        humi    = (buf[2] << 8) | buf[3];                            //湿度
        dist    = (buf[4] << 8) | buf[5];                            //距离
        month = buf[6];
        day = buf[7];
        hour = buf[8];
        minute = buf[9];

        printf("#%d T:%d.%dC H:%d.%d%% D:%dcm %d月%d日%d时%d分 \r\n",
               i + 1,
               temp / 10, temp % 10,
               humi / 10, humi % 10,
               dist,
               month,
               day,
               hour,
               minute);
    }
}
