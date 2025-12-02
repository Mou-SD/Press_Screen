#ifndef BSP_UDP_H_
#define BSP_UDP_H_

#include "udp_port.h"


#ifdef __cplusplus
extern "C" {
#endif
#include "fsl_enet.h"
#include "fsl_phy.h"








typedef struct ethernetif_phy
{
    ENET_Type *base;
    enet_handle_t *handle;
    phy_handle_t  *phy_handle;
    ethernetif_t  *pEthernetif;
}ethernetif_phy_t;









//extern ethernetif_t upd_ethernetif;
int udp_bsp_init(void);

#ifdef __cplusplus
}
#endif
#endif /* RAW_SOCK_H_ */
