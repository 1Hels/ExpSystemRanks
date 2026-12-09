/* Platform hint comes from core address discovery, never PE identity.
   An explicit conflicting setting is rejected; automatic selection must be unique. */
static int choose_platform(int configured,int hint,unsigned mask){
 if(configured<0||configured>3||hint< -1||hint>3)return -2;
 if(hint==-1){if(!configured)return -5;hint=0;}
 if(configured&&hint&&configured!=hint)return -4;
 int choice=configured?configured:hint;
 if(choice)return (mask&(1u<<(choice-1)))?choice-1:-1;
 if(!mask)return -1;
 if(mask&(mask-1))return -3;
 return mask==1?0:mask==2?1:2;
}
