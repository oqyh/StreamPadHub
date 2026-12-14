#pragma once
// Only named keys are accepted. No scripts or command lines are evaluated.
static int keyFromName(const char *s){
    static const struct {const char *name;int key;} keys[]={
      {"Ctrl",17},{"Shift",16},{"Alt",18},{"Win",91},{"Enter",13},{"Tab",9},{"Escape",27},
      {"Space",32},{"Backspace",8},{"Insert",45},{"Delete",46},{"Home",36},{"End",35},
      {"PageUp",33},{"PageDown",34},{"ArrowLeft",37},{"ArrowUp",38},{"ArrowRight",39},
      {"ArrowDown",40},{"PrintScreen",44},{"CapsLock",20},{"Pause",19},{"ScrollLock",145},
      {"Minus",189},{"Equal",187},{"Comma",188},{"Period",190},{"Slash",191},{"Semicolon",186},
      {"Quote",222},{"Backquote",192},{"BracketLeft",219},{"BracketRight",221},{"Backslash",220},
      {"NumpadAdd",107},{"NumpadSubtract",109},{"NumpadDecimal",110},{"NumpadMultiply",106},{"NumpadDivide",111}
    };
    for(size_t i=0;i<sizeof(keys)/sizeof(*keys);i++)if(!strcmp(keys[i].name,s))return keys[i].key;
    if(*s&&!s[1]&&((*s>='A'&&*s<='Z')||(*s>='0'&&*s<='9')))return *s;
    if(*s=='F'&&s[1]&&strlen(s)<=3&&strspn(s+1,"0123456789")==strlen(s+1)){
        int n=atoi(s+1);if(n>0&&n<=24)return 111+n;
    }
    if(strlen(s)==7&&!strncmp(s,"Numpad",6)&&s[6]>='0'&&s[6]<='9')return 96+s[6]-'0';
    return 0;
}
static int decodeChord(const char *value,int keys[5]){
    if(!*value||strlen(value)>127)return 0;
    char buf[128];strcpy(buf,value);char *p=buf;
    for(int n=0;n<5;n++){
        char *end=strchr(p,'+');if(end)*end=0;
        int key=keyFromName(p);if(!key)return 0;
        for(int j=0;j<n;j++)if(keys[j]==key)return 0;
        int modifier=key==16||key==17||key==18||key==91;
        if(!!end!=modifier)return 0;
        keys[n]=key;if(!end)return n+1;
        p=end+1;
    }
    return 0;
}
