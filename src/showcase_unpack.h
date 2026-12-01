/* Lossless showroom codec. Each art block uses one nonzero mask and up
 * to eight literal bytes. Attributes use one bit per 0x0e/0x0f cell.
 * The input lives in the caller's switchable bank. Keep the decoder local.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
static void showroom_upload(const uint8_t *packed,const uint8_t *attr,
                            const uint8_t *map,uint8_t count){
    uint8_t tile=0u,buffer[144],n,j,k,mask,*dst;
    VBK_REG=VBK_ATTRIBUTES;
    while(tile<count){
        n=count-tile;
        if(n>8u)n=8u;
        dst=buffer;
        for(j=0u;j<n;j++){
            mask=*packed++;
            for(k=0u;k<8u;k++){
                *dst++=(mask&1u)?*packed++:0u;
                mask>>=1;
            }
            mask=*packed++;
            for(k=0u;k<8u;k++){
                *dst++=(mask&1u)?*packed++:0u;
                mask>>=1;
            }
        }
        set_bkg_data(tile,n,buffer);
        tile+=n;
    }
    dst=buffer;
    for(j=0u;j<18u;j++){
        mask=*attr++;
        for(k=0u;k<8u;k++){
            *dst++=(uint8_t)(0x0eu|(mask&1u));
            mask>>=1;
        }
    }
    set_bkg_tiles(1u,2u,18u,8u,buffer);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(1u,2u,18u,8u,map);
}
