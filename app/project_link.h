/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
/* v3, 96 bytes per request, two nibbles per byte. A complete validated
   image replaces RAM only. Recheck the local state at commit time. */
enum { LINK_CHUNK=96 };
static SolProject transfer_project;
static unsigned transfer_session,transfer_time,transfer_token,transfer_owner,transfer_op;
static uint32_t project_token(void) {
    project_capture();
    if (!project.s.generation) project.s.generation=1;
    return sol_project_sum(&project);
}
static int project_request(const uint8_t *p,unsigned n) {
    if (n<16 || memcmp(p,sol_header,5) || sol_check(p,n) || p[14]>15) return 0;
    unsigned op=p[6],i=p[8]+128u*p[9],off=i*LINK_CHUNK;
    if ((op!=10 && op!=11) || off>=sizeof project) return 0;
    unsigned len=sizeof project-off;
    if (len>LINK_CHUNK) len=LINK_CHUNK;
    if (n!=16+(op==11?len*2:0)) return 0;
    unsigned token=0;
    for (unsigned j=0;j<5;j++) token|=(unsigned)p[10+j]<<(j*7);
    unsigned status=0;
    uint8_t reply[210]={0xf0,0x7d,'S','O','L','1',3,12,p[7],p[8],p[9]};
    unsigned size=17;
    unsigned now=plat_ms(),session=plat_usb_session();
    if (transfer_session!=session || now-transfer_time>3000) transfer_next=0;
    if (playing || parts || logging || project_run || !plat_usb_alive()) {
        transfer_next=0;
        status=2;
    } else if (!i) {
        if (transfer_next) status=2;
        else {
            unsigned current=project_token();
            if (op==11 && token!=current) status=1;
            else {
                transfer_session=session;
                transfer_owner=p[7];
                transfer_op=op;
                transfer_token=token=current;
                /* Read a stable snapshot. Only hash the live state at the
                   two boundaries, never once per 96-byte packet. */
                if (op==10) {
                    transfer_project=project;
                    transfer_project.s.checksum=token;
                }
            }
        }
    } else if (i!=transfer_next || op!=transfer_op || p[7]!=transfer_owner ||
               token!=transfer_token) status=1;
    if (!status) {
        uint8_t *chunk=(uint8_t *)&transfer_project+off;
        if (op==11) for (unsigned j=0;j<len;j++) {
            if ((p[15+j*2]|p[16+j*2])>15) return 0;
            chunk[j]=p[15+j*2]|(p[16+j*2]<<4);
        }
        transfer_next=i+1;
        transfer_time=now;
        if (off+len==sizeof project) {
            transfer_next=0;
            if (project_token()!=token) status=1;
            else if (op==11) {
                if (!sol_project_ok(&transfer_project)) status=3;
                else {
                    project=transfer_project;
                    project_apply();
                    token=project_token();
                    app_say("STUDIO PROJECT IN RAM","");
                }
            }
        }
        if (!status && op==10) for (unsigned j=0;j<len;j++) {
            reply[size++]=chunk[j]&15;
            reply[size++]=chunk[j]>>4;
        }
    }
    reply[11]=status;
    for (unsigned j=0;j<5;j++) reply[12+j]=(token>>(7*j))&127;
    reply[size]=sol_check(reply+1,size-1);
    reply[size+1]=0xf7;
    plat_sysex_send(reply,size+2);
    return 1;
}
