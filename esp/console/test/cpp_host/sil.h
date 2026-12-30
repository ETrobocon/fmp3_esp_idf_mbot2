#ifndef CPP_HOST_SIL_H
#define CPP_HOST_SIL_H

extern int	sil_locked;

#define SIL_PRE_LOC
#define SIL_LOC_SPN()	(sil_locked++)
#define SIL_UNL_SPN()	(sil_locked--)

#endif /* CPP_HOST_SIL_H */
