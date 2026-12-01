/* Lossless showroom codec. Shared patterns are grouped by exact hull-use
 * mask. Each 8-byte block uses a nonzero mask and literal bytes.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
static void showroom_upload(uint8_t hull,const uint8_t *attr,const uint8_t *map){
    const uint8_t *packed=showroom_patterns;
    uint8_t tile=0u,buffer[144],groups=ST_SHOWROOM_GROUP_COUNT;
    uint8_t selected=(uint8_t)(1u<<hull),n,j,k,mask,*dst;
    VBK_REG=VBK_ATTRIBUTES;
    while(groups--){
        uint8_t use=*packed++,count=*packed++;
        uint16_t bytes=*packed++;
        bytes|=(uint16_t)*packed++<<8;
        if(!(use&selected)){packed+=bytes;tile+=count;continue;}
        while(count){
            n=count>8u?8u:count;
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
            tile+=n;count-=n;
        }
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
