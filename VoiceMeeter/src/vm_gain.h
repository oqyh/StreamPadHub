#pragma once
typedef struct {char names[16][24];int count;} GainTargets;
static int gainTargets(const char *s,GainTargets *targets){
    targets->count=0;
    if(!s||strlen(s)>VM_FIELD_LIMIT)return 0;
    s=vmSpace(s);
    while(*s){
        if(vmPrefix(s,"api:"))s=vmSpace(s+4);
        int strip=vmPrefix(s,"strip");
        if(!strip&&!vmPrefix(s,"bus"))return 0;
        s+=strip?5:3;
        if(*s++!='['||!isdigit((unsigned char)*s))return 0;
        int n=0;
        while(isdigit((unsigned char)*s)){n=10*n+(*s++-'0');if(n>99)return 0;}
        if(*s++!=']'||!vmPrefix(s,".gain"))return 0;
        s=vmSpace(s+5);
        if(*s=='='){
            s=vmSpace(s+1);
            if(*s=='+'||*s=='-')s++;
            int digits=0;
            while(isdigit((unsigned char)*s)){digits++;s++;}
            if(*s=='.'){s++;while(isdigit((unsigned char)*s)){digits++;s++;}}
            if(!digits)return 0;
            s=vmSpace(s);
        }
        if(*s&&*s!=';')return 0;
        char name[24];snprintf(name,sizeof(name),"%s[%d].Gain",strip?"Strip":"Bus",n);
        int i=0;while(i<targets->count&&strcmp(name,targets->names[i]))i++;
        if(i==targets->count){
            if(i>=16)return 0;
            strcpy(targets->names[i],name);targets->count++;
        }
        if(*s)s=vmSpace(s+1);
    }
    return targets->count>0;
}

static const char *gainEvent(SpPad *pad) {
    GainTargets targets;
    if (!gainTargets(sp_field(pad, "targets"), &targets))
        return "Use Strip[2].Gain or Bus[0].Gain. Separate multiple targets with a semicolon.";
    const char *direction = sp_field(pad, "orientation");
    if (*direction && strcmp(direction, "Vertical") && strcmp(direction, "Horizontal"))
        return "Choose Vertical or Horizontal.";

    unsigned event = sp_event(pad);
    if (event == SP_VALIDATE) return NULL;
    if (sp_pressed(pad, NULL) || sp_held(pad)) {
        sp_message(pad, "Open the gain slider in Stream Pad.");
        return NULL;
    }
    if (event != SP_DB_READ && event != SP_DB_WRITE) return "Unsupported gain event.";

    int write = event == SP_DB_WRITE;
    int level = sp_gain_input(pad, 0);
    if (write && (level < -6000 || level > 1200)) return "Gain is outside the mixer range.";
    if (pollVm(vmTime()) < 0) return "Open VoiceMeeter on the Stream Pad PC, then try again.";

    char script[768];
    size_t used = 0;
    for (int i = 0; i < targets.count; i++) {
        float actual;
        if (!readValue(targets.names[i], &actual) || !isfinite(actual) || actual < -60.01f || actual > 12.01f)
            return "VoiceMeeter could not read a gain target. Check all strip and bus numbers.";
        if (!write) {
            if (!i) level = (int)roundf(actual * 100.0f);
            continue;
        }
        int magnitude = level < 0 ? -level : level;
        int len = snprintf(script + used, sizeof(script) - used, "%s%s = %s%d.%02d",
                           i ? ";" : "", targets.names[i], level < 0 ? "-" : "",
                           magnitude / 100, magnitude % 100);
        if (len < 0 || (size_t)len >= sizeof(script) - used) return "Too many gain targets.";
        used += (size_t)len;
    }
    if (write && !writeValues(script)) return "VoiceMeeter could not apply the gain.";
    if (!sp_set_gain(pad, level)) return "Gain is outside the mixer range.";
    return NULL;
}
