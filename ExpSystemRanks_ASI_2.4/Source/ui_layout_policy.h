#ifndef ESR_UI_LAYOUT_POLICY_H
#define ESR_UI_LAYOUT_POLICY_H
/* Preserve approved geometry: native desired height + existing 90 units.
   Capture both baselines before writing either; never add 90 twice. */
static int esr_layout_near(float a,float b){float delta=a-b;return delta>-.6f&&delta<.6f;}
static int esr_layout_targets(float targets[2],const float x[2],const float y[2]){
 for(int i=0;i<2;i++)if(!targets[i]&&!(x[i]>=450&&x[i]<=850&&y[i]>=250&&y[i]<=650))return 0;
 for(int i=0;i<2;i++)if(!targets[i])targets[i]=(float)(unsigned)(y[i]+.5f)+90.f;
 return 1;
}
/* Short initial fallback after an unavailable prepass, then bounded polling. */
static unsigned esr_layout_retry_ticks(unsigned attempts){return attempts>=12?50:attempts<=3?1:5;}
#endif
