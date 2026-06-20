#ifndef __W25Q64_H
#define __W25Q64_H

void W25Q64_Init(void);
void W25Q64_ReadID(uint8_t *MID, uint16_t *DID);
void W25Q64_PageProgram(uint32_t Address, uint8_t *DataArray, uint16_t Count);
void W25Q64_SectorErase(uint32_t Address);
void W25Q64_ReadData(uint32_t Address, uint8_t *DataArray, uint32_t Count);
void Storage_Save(int16_t temp, uint16_t humi, uint16_t dist, uint8_t month, uint8_t day, uint8_t hour, uint8_t minute);
void Storage_Read(uint8_t n);
void Storage_Init(void);

extern write_addr;

#endif
