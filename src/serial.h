
unsigned char* serial_get_regs(unsigned char addr);
void serial_write_regs(unsigned char addr, unsigned char dat);
void serial_tick();
void serial_set_fd(int fd);
