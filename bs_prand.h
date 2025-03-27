/*

File name: bs_prand.h

*/

#ifndef __BS_PRAND_H__
#define __BS_PRAND_H__

class BsQRand
{
private:
	int seed;
public:
	void Init(int initSeed=0x76543210) { seed = initSeed; }
	void	SetSeed(int newSeed)   { seed = newSeed;  }
	int		Rand(int scale);	
	int		Rand();
};


#endif // __BS_PRAND_H__
