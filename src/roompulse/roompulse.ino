#include <DHT.h>
const int PIR=27, IRA=32, IRB=33, LDR=34, DHTPIN=4, LAMP=26, FAN=25, LED=2;
const int RELAY_ON=LOW, RELAY_OFF=HIGH;   // tukar jika relay aktif-HIGH
const int IR_HIT=LOW;                     // modul IR umumnya LOW saat terhalang
DHT dht(DHTPIN, DHT11);
unsigned long pirTotal=0, inTotal=0, outTotal=0, tSend=0, tDht=0, tFirst=0, tClear=0;
int first=0, lastPir=0, lamp=0, fan=0; char state='V';
bool waitClear=false; float t=-1, h=-1; String cmd;

void setup(){
  Serial.begin(115200);
  pinMode(PIR,INPUT); pinMode(IRA,INPUT); pinMode(IRB,INPUT); pinMode(LED,OUTPUT);
  digitalWrite(LAMP,RELAY_OFF); digitalWrite(FAN,RELAY_OFF);
  pinMode(LAMP,OUTPUT); pinMode(FAN,OUTPUT); dht.begin();
}

void door(){            // A lalu B = masuk, B lalu A = keluar
  bool a=digitalRead(IRA)==IR_HIT, b=digitalRead(IRB)==IR_HIT;
  unsigned long now=millis();
  if(waitClear){
    if(a||b) tClear=now; else if(now-tClear>300){waitClear=false; first=0;}
    return;
  }
  if(first==0){ if(a!=b){first=a?1:2; tFirst=now;} return; }
  if((first==1&&b)||(first==2&&a)){
    if(first==1) inTotal++; else outTotal++;
    waitClear=true; tClear=now;
  } else if(now-tFirst>1500){ waitClear=true; tClear=now; }
}

void apply(){           // perintah: C,lampu,kipas,state  atau  R
  if(cmd=="R"){pirTotal=inTotal=outTotal=0; return;}
  int l,f; char s;
  if(sscanf(cmd.c_str(),"C,%d,%d,%c",&l,&f,&s)==3){
    lamp=l; fan=f; state=s;
    digitalWrite(LAMP,l?RELAY_ON:RELAY_OFF);
    digitalWrite(FAN,f?RELAY_ON:RELAY_OFF);
  }
}                       // koneksi putus: relay tetap di keadaan terakhir

void loop(){
  door();
  int p=digitalRead(PIR); if(p&&!lastPir) pirTotal++; lastPir=p;
  while(Serial.available()){
    char c=Serial.read();
    if(c=='\n'){cmd.trim(); apply(); cmd="";} else cmd+=c;
  }
  digitalWrite(LED, state=='A' ? HIGH : state=='Q' ? (millis()/500)%2 : LOW);
  if(millis()-tDht>3000){
    tDht=millis(); float nt=dht.readTemperature(), nh=dht.readHumidity();
    t=isnan(nt)?-1:nt; h=isnan(nh)?-1:nh;
  }
  if(millis()-tSend>=1000){
    tSend=millis();
    Serial.printf("{\"pir\":%d,\"ir_a\":%d,\"ir_b\":%d,\"ldr\":%d,\"temp\":%.1f,\"hum\":%.1f,\"pir_total\":%lu,\"in_total\":%lu,\"out_total\":%lu,\"lamp\":%d,\"fan\":%d}\n",
      p,digitalRead(IRA)==IR_HIT,digitalRead(IRB)==IR_HIT,analogRead(LDR),t,h,pirTotal,inTotal,outTotal,lamp,fan);
  }
  delay(5);
}
