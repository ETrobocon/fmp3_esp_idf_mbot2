/*
 *  C++ API（esp/cyberpi_api_cpp）をホストで試すための，カーネルの偽物。実体は test_cyberpi_cpp.cpp
 */
#ifndef CPP_HOST_KERNEL_H
#define CPP_HOST_KERNEL_H

#include <stdbool.h>
#include <stdint.h>

typedef int				ER, ID, PRI;
typedef intptr_t		EXINF;
typedef unsigned int	uint_t;
typedef uint32_t		RELTIM, TMO, HRTCNT;

#define E_OK	0
#define E_OBJ	(-41)

extern ER		loc_mtx(ID mtxid);
extern ER		unl_mtx(ID mtxid);
extern ER		dly_tsk(RELTIM time);
extern ER		tslp_tsk(TMO time);
extern ER		slp_tsk(void);
extern ER		wup_tsk(ID tskid);
extern ER		act_tsk(ID tskid);
extern ER		ext_ker(void);
extern ER		ext_tsk(void);
extern HRTCNT	fch_hrt(void);

#endif /* CPP_HOST_KERNEL_H */
