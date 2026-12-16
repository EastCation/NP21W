#pragma once

#ifndef NP2_STATUSBAR_H
#define NP2_STATUSBAR_H

#ifdef __cplusplus
extern "C" {
#endif

void statusbar_initialize(void);
void statusbar_create(void);
void statusbar_destroy(void);
void statusbar_update(void);

void statusbar_fddaccess(UINT8 drv);
void statusbar_hddaccess(UINT8 drv);
void statusbar_netaccess(void);
void statusbar_soundaccess(void);

#ifdef __cplusplus
}
#endif

#endif
