#include <stdio.h>
#include <stdint.h>
#include "felucca_api.h"
void fel_dbg(void);
int main(void){ int32_t b[128]; fel_boot(); fel_dbg(); fel_test_play(); for(int i=0;i<2000;i++) fel_render(b,64,0); fel_dbg(); return 0; }
