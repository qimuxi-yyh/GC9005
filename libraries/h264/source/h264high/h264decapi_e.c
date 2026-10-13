#include "basetype.h"
#include "h264hwd_container.h"
#include "h264decapi_e.h"

/*------------------------------------------------------------------------------

    Function: H264DecNextChPicture

        Functional description:

        Input:
            decInst     decoder instance.

        Output:
            pOutput     pointer to output structure

        Returns:
            H264DEC_OK            no pictures available for display
            H264DEC_PIC_RDY       picture available for display
            H264DEC_PARAM_ERROR     invalid parameters

------------------------------------------------------------------------------*/
H264DecRet H264DecNextChPicture(H264DecInst decInst,
                              u32 **pOutput, u32 *addr)
{
    decContainer_t *pDecCont = (decContainer_t *) decInst;

    if(decInst == NULL || pOutput == NULL || addr == NULL)
    {
        return (H264DEC_PARAM_ERROR);
    }

    /* Check for valid decoder instance */
    if(pDecCont->checksum != pDecCont)
    {
        return (H264DEC_NOT_INITIALIZED);
    }

    if (pDecCont->storage.enable2ndChroma && pDecCont->storage.pCh2)
    {
        *pOutput = pDecCont->storage.pCh2;
        *addr = pDecCont->storage.bCh2;
        return (H264DEC_PIC_RDY);
    }
    else
    {
        return (H264DEC_OK);
    }
}
