/* Lifecycle and payload contracts. Host models do not establish electrical safety. */
#include <stdio.h>
#include <string.h>
#include "sim_modem.h"
#include "app_payload.h"
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL %s:%d: %s\n",__FILE__,__LINE__,#x); return 1; } } while (0)
static sim_modem_t modem;
static ts_bear9704_t bear;
static ts_platform_t base;
static bool uart, supply_ok=true, enable;
static unsigned starts, stops, order_errors;
static bool overread, drop_booted_after_read;
static bool charged;
static bool supply_ready(void *u) { (void)u; return charged; }
static int16_t serial_read(void *u,uint8_t *dst,size_t cap) {
 int16_t n=overread ? 2 : base.serial_read(u,dst,cap);
 if(n==1 && drop_booted_after_read) modem.booted=false;
 return n;
}
static void uart_enable(void *u,bool on) { if(on && !modem.booted) ++order_errors; if(!on && uart && modem.booted && !enable) ++order_errors; uart=on; base.uart_enable(u,on); }
static bool power_start(void *u) { ++starts; if(!supply_ok)return false; enable=true; return base.power_start(u); }
static void power_stop(void *u) { if(modem.booted && !uart)++order_errors; enable=false; ++stops; base.power_stop(u); }
static int init(void) {
 ts_platform_t p; sim_init(&modem);base=sim_platform(&modem);p=base;
 p.uart_enable=uart_enable;p.power_start=power_start;p.power_stop=power_stop;p.serial_read=serial_read;
 uart=enable=overread=drop_booted_after_read=false;starts=stops=order_errors=0;supply_ok=true;
 CHECK(ts_bear_init(&bear,&p,sim_on_event,&modem)==TS_OK);return 0;
}
static int ready(void) { CHECK(!init());CHECK(ts_bear_start(&bear)==TS_OK);modem.booted=true;sim_run(&bear,&modem,3000);CHECK(ts_bear_is_ready(&bear));return 0; }
int main(int argc,char **argv) {
 const char *name=argc>1?argv[1]:"";
 if(!strcmp(name,"delayed_boot")) {
  CHECK(!init());CHECK(ts_bear_start(&bear)==TS_OK);sim_run(&bear,&modem,29000);
  CHECK(!uart && !stops && !modem.sent_log[0]);modem.booted=true;sim_run(&bear,&modem,3000);CHECK(ts_bear_is_ready(&bear));CHECK(!order_errors);
 } else if(!strcmp(name,"incomplete_reply")) {
  CHECK(!init());sim_override(&modem,"GET apiVersion","200 apiVersion {\"active_version\":");
  CHECK(ts_bear_start(&bear)==TS_OK);modem.booted=true;sim_run(&bear,&modem,(int)TS_CMD_TIMEOUT_MS+20);
  CHECK(ts_bear_state(&bear)==TS_FAULT);CHECK(!sim_saw(&modem,TS_EVENT_READY));
 } else if(!strcmp(name,"interrupted_command")) {
  CHECK(!ready());CHECK(ts_bear_request_signal(&bear)==TS_OK);modem.write_error=1;sim_run(&bear,&modem,10);
  CHECK(ts_bear_state(&bear)==TS_FAULT);CHECK(!uart);CHECK(!order_errors);
  modem.write_error=0;modem.cmd_len=0;CHECK(ts_bear_start(&bear)==TS_OK);modem.booted=true;sim_run(&bear,&modem,3000);CHECK(ts_bear_is_ready(&bear));
 } else if(!strcmp(name,"unknown_delivery")) {
  uint8_t payload=1;char log[sizeof modem.sent_log];CHECK(!ready());modem.event_count=0;
  sim_override(&modem,"PUT messageOriginateSegment","");CHECK(ts_bear_send(&bear,1234,&payload,1)==TS_OK);
  sim_run(&bear,&modem,200);CHECK(sim_saw(&modem,TS_EVENT_MO_ACCEPTED));CHECK(!sim_saw(&modem,TS_EVENT_MO_DELIVERED));
  sim_run(&bear,&modem,(int)TS_MO_TIMEOUT_MS);CHECK(sim_saw(&modem,TS_EVENT_MO_FAILED));CHECK(!sim_saw(&modem,TS_EVENT_MO_DELIVERED));
  memcpy(log,modem.sent_log,sizeof log);sim_run(&bear,&modem,10000);CHECK(!memcmp(log,modem.sent_log,sizeof log));
 } else if(!strcmp(name,"shutdown_order")) {
  CHECK(!ready());modem.hold_booted=true;CHECK(ts_bear_shutdown(&bear)==TS_OK);sim_run(&bear,&modem,100);
  CHECK(strstr(modem.sent_log,"\"state\":\"inactive\""));CHECK(uart && !enable && stops==1 && !order_errors);
  sim_queue(&modem,"\n\x11\x13");sim_run(&bear,&modem,2);CHECK(!sim_saw(&modem,TS_EVENT_ERROR));
  sim_queue(&modem,"299 simStatus {\"card_present\":true,\n");
  sim_run(&bear,&modem,2);CHECK(!sim_saw(&modem,TS_EVENT_ERROR));
  sim_queue(&modem,"\"sim_connected\":false,\"iccid\":\"\"}\r");
  sim_run(&bear,&modem,2);CHECK(!sim_saw(&modem,TS_EVENT_ERROR));
  CHECK(!sim_saw(&modem,TS_EVENT_STOPPED));CHECK(ts_bear_start(&bear)==TS_ERR_BUSY);
  modem.booted=false;sim_run(&bear,&modem,2);CHECK(!uart && sim_saw(&modem,TS_EVENT_STOPPED));
  {
   uint8_t payload=42;
   CHECK(!ready());CHECK(ts_bear_send(&bear,1234,&payload,1)==TS_OK);
   sim_run(&bear,&modem,3000);CHECK(ts_bear_is_ready(&bear) && bear.mo_context);
   sim_override(&modem,"PUT messageOriginateSegment","200 messageOriginateSegment {\"topic_id\":1234,\"message_id\":9}\r");
   modem.event_count=0;modem.hold_booted=true;
   CHECK(ts_bear_shutdown(&bear)==TS_OK);sim_run(&bear,&modem,100);
   modem.sent_log[0]='\0';
   {
    char request[160];
    snprintf(request,sizeof request,"299 messageOriginateSegment {\"topic_id\":1234,\"message_id\":%u,\"segment_start\":0,\"segment_length\":1}\r",bear.message_id);
    sim_queue(&modem,request);sim_run(&bear,&modem,100);
   }
   CHECK(strstr(modem.sent_log,"PUT messageOriginateSegment"));
   CHECK(strstr(modem.sent_log,"\"data\":\"Kg==\""));
   CHECK(!sim_saw(&modem,TS_EVENT_ERROR));
   CHECK(!sim_saw(&modem,TS_EVENT_MO_DELIVERED));
   CHECK(!bear.down_segment_reply && uart && !enable);
   modem.booted=false;sim_run(&bear,&modem,1);
   CHECK(sim_saw(&modem,TS_EVENT_STOPPED) && !uart);
  }
  {
   unsigned variant;
   for(variant=0;variant<14;variant++) {
    uint8_t payload=42;char request[160];
    CHECK(!ready());CHECK(ts_bear_send(&bear,1234,&payload,1)==TS_OK);
    sim_run(&bear,&modem,3000);CHECK(ts_bear_is_ready(&bear));
    sim_override(&modem,"PUT messageOriginateSegment",
       variant==3 ? "200 messageOriginateSegment {\"topic_id\":1234,\"message_id\":10}\r" :
       variant==4 ? "200 messageOriginateSegment {\"topic_id\":1235,\"message_id\":9}\r" :
       variant==5 ? "200 messageOriginateSegment {}\r" :
       variant==12 ? "200 messageOriginateSegment {\"topic_id\":1234}\r" :
       variant==13 ? "400 messageOriginateSegment {\"topic_id\":1234,\"message_id\":9}\r" :
       variant>=7 ? "" :
                    "200 messageOriginateSegment {\"topic_id\":1234,\"message_id\":9}\r");
    modem.event_count=0;modem.hold_booted=true;
    CHECK(ts_bear_shutdown(&bear)==TS_OK);sim_run(&bear,&modem,100);
    snprintf(request,sizeof request,"299 messageOriginateSegment {\"topic_id\":1234,\"message_id\":%u,\"segment_start\":0,\"segment_length\":%u}\r",
             variant==1?10u:9u,variant==0?100u:1u);
    if(variant==2)modem.write_error=1;
    if(variant==6)modem.write_error=2;
    sim_queue(&modem,request);
    if(variant==9)sim_queue(&modem,request);
    sim_run(&bear,&modem,variant==8||variant==11?2:100);
    if(variant==10||variant==11) {
     CHECK(bear.down_segment_reply);
     if(variant==10)sim_queue(&modem,request);
     sim_queue(&modem,"200 messageOriginateSegment {\"topic_id\":1234,\"message_id\":9}\r");
     sim_run(&bear,&modem,2);
    }
    if(variant==8)CHECK(bear.tx_len>bear.tx_pos);
    else if(variant==7)CHECK(bear.down_segment_reply);
    else CHECK(sim_saw(&modem,TS_EVENT_ERROR));
    CHECK(!sim_saw(&modem,TS_EVENT_MO_DELIVERED) && uart && !enable);
    modem.booted=false;sim_run(&bear,&modem,1);
    CHECK(ts_bear_state(&bear)==TS_FAULT && !sim_saw(&modem,TS_EVENT_STOPPED));
   }
  }
 } else if(!strcmp(name,"shutdown_unhandled")) {
  char log[sizeof modem.sent_log];
  CHECK(!ready());modem.hold_booted=true;
  CHECK(ts_bear_shutdown(&bear)==TS_OK);sim_run(&bear,&modem,100);
  sim_queue(&modem,"299 unknownNotification {}\r");sim_run(&bear,&modem,2);
  CHECK(modem.last_detail==TS_ERR_UNSUPPORTED && uart && !enable);
  modem.booted=false;sim_run(&bear,&modem,1);
  CHECK(ts_bear_state(&bear)==TS_FAULT && !sim_saw(&modem,TS_EVENT_STOPPED));
  CHECK(!ready());modem.hold_booted=true;
  CHECK(ts_bear_shutdown(&bear)==TS_OK);sim_run(&bear,&modem,100);
  CHECK(uart && !enable && modem.booted);strcpy(log,modem.sent_log);
  sim_queue(&modem,"299 messageOriginateSegment {\"topic_id\":1234,\"message_id\":9}\r");
  sim_run(&bear,&modem,20);CHECK(uart && !strcmp(log,modem.sent_log));
  CHECK(sim_saw(&modem,TS_EVENT_ERROR) && modem.last_detail==TS_ERR_UNSUPPORTED);
  CHECK(!sim_saw(&modem,TS_EVENT_STOPPED));
  sim_queue(&modem,"partial");sim_run(&bear,&modem,2);
  modem.booted=false;sim_run(&bear,&modem,2);
  CHECK(!uart && ts_bear_state(&bear)==TS_FAULT && !sim_saw(&modem,TS_EVENT_STOPPED));
  /* The driver must bound work per poll even if the modem never sends CR. */
  CHECK(!ready());modem.hold_booted=true;
  CHECK(ts_bear_shutdown(&bear)==TS_OK);sim_run(&bear,&modem,100);
  {
   char incoming[TS_POLL_BYTE_BUDGET+2u];
   memset(incoming,'x',sizeof incoming-1u);incoming[sizeof incoming-1u]='\0';
   sim_queue(&modem,incoming);sim_run(&bear,&modem,1);
   CHECK(modem.reply_pos==TS_POLL_BYTE_BUDGET && uart && !enable);
   CHECK(!sim_saw(&modem,TS_EVENT_ERROR) && !sim_saw(&modem,TS_EVENT_STOPPED));
   sim_run(&bear,&modem,1);
   CHECK(modem.reply_pos==0u && modem.reply_len==0u);
  }
  modem.booted=false;sim_run(&bear,&modem,1);
  CHECK(!uart && ts_bear_state(&bear)==TS_FAULT && !sim_saw(&modem,TS_EVENT_STOPPED));
  /* BOOTED may fall between byte reads; stop draining and release the UART. */
  CHECK(!ready());modem.hold_booted=true;
  CHECK(ts_bear_shutdown(&bear)==TS_OK);sim_run(&bear,&modem,100);
  sim_queue(&modem,"ab");drop_booted_after_read=true;sim_run(&bear,&modem,1);
  CHECK(modem.reply_pos==1u && !uart && ts_bear_state(&bear)==TS_FAULT);
  CHECK(modem.last_detail==TS_ERR_PROTOCOL && !sim_saw(&modem,TS_EVENT_STOPPED));
  /* Broken framing and overlong input fail closed but continue draining. */
  CHECK(!ready());modem.hold_booted=true;
  CHECK(ts_bear_shutdown(&bear)==TS_OK);sim_run(&bear,&modem,100);
  sim_queue(&modem,"bad frame\r");sim_run(&bear,&modem,2);
  CHECK(modem.last_detail==TS_ERR_PROTOCOL && uart);
  sim_queue(&modem,"more\r");sim_run(&bear,&modem,2);
  modem.booted=false;sim_run(&bear,&modem,1);
  CHECK(ts_bear_state(&bear)==TS_FAULT && !sim_saw(&modem,TS_EVENT_STOPPED));
  CHECK(!ready());modem.hold_booted=true;
  CHECK(ts_bear_shutdown(&bear)==TS_OK);sim_run(&bear,&modem,100);
  sim_queue(&modem,"200 simStatus {}\r");sim_run(&bear,&modem,2);
  CHECK(modem.last_detail==TS_ERR_UNSUPPORTED && uart);
  modem.booted=false;sim_run(&bear,&modem,1);
  CHECK(ts_bear_state(&bear)==TS_FAULT && !sim_saw(&modem,TS_EVENT_STOPPED));
  CHECK(!ready());modem.hold_booted=true;
  CHECK(ts_bear_shutdown(&bear)==TS_OK);sim_run(&bear,&modem,100);
  {
   unsigned i;
   for(i=0;i<TS_LINE_CAP/32u+1u;i++) {
    sim_queue(&modem,"xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx");sim_run(&bear,&modem,1);
   }
  }
  CHECK(modem.last_detail==TS_ERR_PROTOCOL && uart);
  sim_queue(&modem,"discarded\r");sim_run(&bear,&modem,1);
  modem.booted=false;sim_run(&bear,&modem,1);
  CHECK(ts_bear_state(&bear)==TS_FAULT && !sim_saw(&modem,TS_EVENT_STOPPED));
  CHECK(!ready());modem.hold_booted=true;
  CHECK(ts_bear_shutdown(&bear)==TS_OK);sim_run(&bear,&modem,100);
  modem.reply[0]=0;modem.reply[1]='\r';modem.reply_len=2;modem.reply_pos=0;
  sim_run(&bear,&modem,1);CHECK(modem.last_detail==TS_ERR_PROTOCOL && uart);
  modem.booted=false;sim_run(&bear,&modem,1);
  CHECK(ts_bear_state(&bear)==TS_FAULT && !sim_saw(&modem,TS_EVENT_STOPPED));
 } else if(!strcmp(name,"shutdown_read_error")) {
  CHECK(!ready());modem.hold_booted=true;
  CHECK(ts_bear_shutdown(&bear)==TS_OK);sim_run(&bear,&modem,100);
  modem.read_error=1;sim_run(&bear,&modem,10);
  CHECK(uart && !enable && modem.last_detail==TS_ERR_IO && !sim_saw(&modem,TS_EVENT_STOPPED));
  modem.read_error=0;modem.booted=false;sim_run(&bear,&modem,2);
  CHECK(!uart && ts_bear_state(&bear)==TS_FAULT && !sim_saw(&modem,TS_EVENT_STOPPED));
  CHECK(!ready());modem.hold_booted=true;
  CHECK(ts_bear_shutdown(&bear)==TS_OK);sim_run(&bear,&modem,100);
  overread=true;sim_run(&bear,&modem,2);
  CHECK(uart && modem.last_detail==TS_ERR_IO && !sim_saw(&modem,TS_EVENT_STOPPED));
  overread=false;modem.booted=false;sim_run(&bear,&modem,2);
  CHECK(!uart && ts_bear_state(&bear)==TS_FAULT && !sim_saw(&modem,TS_EVENT_STOPPED));
 } else if(!strcmp(name,"shutdown_timeout_late")) {
  CHECK(!ready());modem.hold_booted=true;
  CHECK(ts_bear_shutdown(&bear)==TS_OK);sim_run(&bear,&modem,(int)TS_SHUTDOWN_TIMEOUT_MS+100);
  CHECK(ts_bear_state(&bear)==TS_FAULT && uart && !enable);
  CHECK(modem.last_detail==TS_ERR_TIMEOUT && !sim_saw(&modem,TS_EVENT_STOPPED));
  CHECK(ts_bear_start(&bear)==TS_ERR_BUSY);
  modem.booted=false;CHECK(ts_bear_start(&bear)==TS_ERR_BUSY);
  sim_run(&bear,&modem,2);CHECK(!uart && ts_bear_state(&bear)==TS_FAULT);
  CHECK(!sim_saw(&modem,TS_EVENT_STOPPED));
 } else if(!strcmp(name,"shutdown_bad_ack")) {
  CHECK(!ready());sim_override(&modem,"PUT operationalState","200 operationalState {\"state\":\"active\"}\r");
  CHECK(ts_bear_shutdown(&bear)==TS_OK);sim_run(&bear,&modem,100);
  CHECK(ts_bear_state(&bear)==TS_FAULT && !sim_saw(&modem,TS_EVENT_STOPPED));
  CHECK(modem.last_detail==TS_ERR_PROTOCOL);
  CHECK(!ready());sim_override(&modem,"PUT operationalState","200 operationalState {}\r");
  CHECK(ts_bear_shutdown(&bear)==TS_OK);sim_run(&bear,&modem,100);
  CHECK(ts_bear_state(&bear)==TS_FAULT && modem.last_detail==TS_ERR_PROTOCOL);
  CHECK(!sim_saw(&modem,TS_EVENT_STOPPED));
 } else if(!strcmp(name,"shutdown_early_ack")) {
  CHECK(!ready());CHECK(ts_bear_shutdown(&bear)==TS_OK);
  sim_queue(&modem,"200 operationalState {\"state\":\"inactive\"}\r");
  sim_run(&bear,&modem,100);
  CHECK(ts_bear_state(&bear)==TS_FAULT && modem.last_detail==TS_ERR_PROTOCOL);
  CHECK(!sim_saw(&modem,TS_EVENT_STOPPED));
 } else if(!strcmp(name,"shutdown_fault_hold")) {
  CHECK(!ready());modem.hold_booted=true;
  CHECK(ts_bear_request_signal(&bear)==TS_OK);modem.write_error=1;
  sim_run(&bear,&modem,10);
  CHECK(ts_bear_state(&bear)==TS_POWERING_DOWN && uart && !enable && !order_errors);
  CHECK(!sim_saw(&modem,TS_EVENT_STOPPED));modem.write_error=0;
  modem.booted=false;sim_run(&bear,&modem,2);
  CHECK(!uart && ts_bear_state(&bear)==TS_FAULT && !sim_saw(&modem,TS_EVENT_STOPPED));
 } else if(!strcmp(name,"power_cycles")) {
  unsigned i;CHECK(!init());for(i=0;i<100;i++) {
   modem.sent_log[0]=0;modem.event_count=0;CHECK(ts_bear_start(&bear)==TS_OK);modem.booted=true;
   sim_run(&bear,&modem,3000);CHECK(ts_bear_is_ready(&bear));CHECK(ts_bear_shutdown(&bear)==TS_OK);
   sim_run(&bear,&modem,100);CHECK(ts_bear_state(&bear)==TS_OFF && !uart && !order_errors);
  }CHECK(starts==100 && stops==100);
 } else if(!strcmp(name,"payload_topic")) {
  uint8_t data[TS_MAX_PAYLOAD+1]={0};CHECK(!ready());CHECK(ts_bear_send(&bear,0,data,1)==TS_ERR_CAPACITY);
  CHECK(ts_bear_send(&bear,63,data,1)==TS_ERR_CAPACITY);CHECK(ts_bear_send(&bear,1234,data,sizeof data)==TS_ERR_CAPACITY);
  CHECK(ts_bear_send(&bear,1234,data,TS_MAX_PAYLOAD)==TS_OK);
  printf("Host sizeof driver=%zu; target size/stack still NOT RUN\n",sizeof bear);
 } else if(!strcmp(name,"decoder_vector")) {
  app_reading_t r={0x1234,-123};uint8_t data[4];size_t n,bits;
  CHECK(app_payload_encode(&r,data,sizeof data,&n,&bits));CHECK(n==4 && bits==32);
  CHECK(data[0]==0x12 && data[1]==0x34 && data[2]==0xff && data[3]==0x85);
 } else if(!strcmp(name,"invalid_supply")) {
  CHECK(!init());supply_ok=false;CHECK(ts_bear_start(&bear)==TS_ERR_IO);CHECK(ts_bear_state(&bear)==TS_OFF && !uart);
 } else if(!strcmp(name,"unexpected_reset")) {
  CHECK(!ready());modem.booted=false;sim_run(&bear,&modem,100);
  CHECK(!ts_bear_is_ready(&bear));CHECK(!uart);
 } else if(!strcmp(name,"restart_booted_high")) {
  CHECK(!ready());modem.hold_booted=true;CHECK(ts_bear_shutdown(&bear)==TS_OK);
  sim_run(&bear,&modem,(int)TS_BOOT_TIMEOUT_MS+100);CHECK(ts_bear_state(&bear)==TS_FAULT && modem.booted);
  { unsigned old=starts;CHECK(ts_bear_start(&bear)!=TS_OK);CHECK(starts==old); }
 } else if(!strcmp(name,"boot_timeout_sequence")) {
  CHECK(!init());CHECK(ts_bear_start(&bear)==TS_OK);sim_run(&bear,&modem,(int)TS_BOOT_TIMEOUT_MS+100);
  CHECK(sim_saw(&modem,TS_EVENT_ERROR));CHECK(stops==0); /* Must not negate ENABLE before BOOTED rises. */
 } else if(!strcmp(name,"charge_gate")) {
  CHECK(!init());bear.port.supply_ready=supply_ready;charged=false;
  modem.now=UINT32_MAX-100u;CHECK(ts_bear_start(&bear)==TS_OK);
  CHECK(ts_bear_state(&bear)==TS_CHARGING && starts==0 && !uart);
  CHECK(!strcmp(ts_state_name(TS_CHARGING),"TS_CHARGING"));
  CHECK(!strcmp(ts_result_name(TS_ERR_SUPPLY),"TS_ERR_SUPPLY"));
  CHECK(ts_bear_start(&bear)==TS_ERR_BUSY);sim_run(&bear,&modem,60000);
  CHECK(starts==0 && !uart && !modem.sent_log[0]);charged=true;
  sim_run(&bear,&modem,1);CHECK(starts==1 && ts_bear_state(&bear)==TS_BOOTING);
  sim_run(&bear,&modem,(int)TS_BOOT_TIMEOUT_MS-1);CHECK(ts_bear_state(&bear)==TS_BOOTING);
  modem.booted=true;sim_run(&bear,&modem,3000);CHECK(ts_bear_can_send(&bear));
  CHECK(ts_bear_shutdown(&bear)==TS_OK);sim_run(&bear,&modem,100);
  CHECK(ts_bear_start(&bear)==TS_OK && starts==2); /* Already-qualified supply. */
 } else if(!strcmp(name,"charge_faults")) {
  CHECK(!init());bear.port.supply_ready=supply_ready;charged=false;
  CHECK(ts_bear_start(&bear)==TS_OK);sim_run(&bear,&modem,(int)TS_CHARGE_TIMEOUT_MS);
  CHECK(ts_bear_state(&bear)==TS_FAULT && starts==0 && !uart);
  CHECK(modem.last_detail==TS_ERR_SUPPLY && !sim_saw(&modem,TS_EVENT_STOPPED));
  CHECK(ts_bear_start(&bear)==TS_OK);charged=true;supply_ok=false;
  sim_run(&bear,&modem,1);CHECK(ts_bear_state(&bear)==TS_FAULT && modem.last_detail==TS_ERR_SUPPLY);
  charged=false;CHECK(ts_bear_start(&bear)==TS_OK);modem.booted=true;
  sim_run(&bear,&modem,1);CHECK(ts_bear_state(&bear)==TS_FAULT && modem.last_detail==TS_ERR_SUPPLY);
  CHECK(ts_bear_start(&bear)==TS_ERR_BUSY);
 } else if(!strcmp(name,"charge_cancel")) {
  CHECK(!init());bear.port.supply_ready=supply_ready;charged=false;
  CHECK(ts_bear_start(&bear)==TS_OK);CHECK(ts_bear_shutdown(&bear)==TS_OK);
  sim_run(&bear,&modem,1);CHECK(ts_bear_state(&bear)==TS_OFF && starts==0);
  CHECK(sim_saw(&modem,TS_EVENT_STOPPED));
 } else if(!strcmp(name,"send_readiness")) {
  uint8_t byte=1;CHECK(!ready());CHECK(!ts_bear_can_send(NULL));
  CHECK(ts_bear_can_send(&bear));CHECK(ts_bear_request_imei(&bear)==TS_OK);
  CHECK(ts_bear_is_ready(&bear) && !ts_bear_can_send(&bear));
  CHECK(ts_bear_send(&bear,1234,&byte,1)==TS_ERR_NOT_READY);
  sim_run(&bear,&modem,100);CHECK(ts_bear_can_send(&bear));
  bear.tx_len=1;bear.tx_pos=0;CHECK(!ts_bear_can_send(&bear));bear.tx_len=0;
  CHECK(ts_bear_send(&bear,1234,&byte,1)==TS_OK);CHECK(!ts_bear_can_send(&bear));
 } else {fprintf(stderr,"Unknown case\n");return 2;}
 printf("PASS %s (host model only)\n",name);return 0;
}
