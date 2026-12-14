static void rank_tick(U engine,float dt,unsigned char idle){
 /* Preserve original Tick and all arguments. Run only after it returns. */
 /* Late calls retain the original target; only the claimed job may read bindings. */
 U original=__atomic_load_n(&tick_original,__ATOMIC_ACQUIRE);
 ((void(*)(U,float,unsigned char))original)(engine,dt,idle);
 int expected=1;if(!__atomic_compare_exchange_n(&request_state,&expected,2,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))return;
 if(engine!=rank_engine.obj){__atomic_store_n(&request_state,1,__ATOMIC_RELEASE);return;}

 admitted++;
}
