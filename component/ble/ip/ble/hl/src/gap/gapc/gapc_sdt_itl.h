#ifndef GAPC_SDT_ITL_H_
#define GAPC_SDT_ITL_H_

/// Structure of handlers
typedef struct gapc_sdt_handler
{
    /// Timer Handler
    gapc_sdt_timer_handler_t timer;
    /// Function defer handler
    gapc_sdt_defer_handler_t defer;
} gapc_sdt_handler_t;

typedef struct
{
    gapc_sdt_handler_t* (*gapc_get_sdt_handler)(gapc_sdt_t* p_hdl);
} indir_gapc_sdt_itl_api_tbl_t;
extern indir_gapc_sdt_itl_api_tbl_t gapc_sdt_itl_api_tbl;

#define gapc_get_sdt_handler(p_hdl) gapc_sdt_itl_api_tbl.gapc_get_sdt_handler(p_hdl)
#endif
