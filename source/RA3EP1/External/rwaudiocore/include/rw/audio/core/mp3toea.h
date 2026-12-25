#pragma once

namespace GplLame
{

class Bit_Reserve 
{
public:
	Bit_Reserve() { reset(); }
	~Bit_Reserve() {}

	void reset();
	unsigned int hsstell() const;
	unsigned int hgetbits(unsigned int N);
	void hputbuf(int val);
	void rewindNbytes(int N);

private:
	unsigned int inptr,outptr,cached,cachedata;
	unsigned char buffer[2048];
};

class MP3toEA
{
public:
	MP3toEA() { reset(); }
	~MP3toEA() {}

	void reset();
	int parse(unsigned char* buffer);
	int getgranulecount();
	void getgranule(int num, unsigned char* &buffer, int &len);
	int getgranulesize(int num);

private:
	unsigned GetBits(unsigned n);
	void PutBits(int granule, unsigned val, unsigned n);

	Bit_Reserve bitres;
	int framestart;
	int granulecount;
	unsigned inbitptr;
	unsigned ountbitptr[2];
	unsigned char *inbuffer;
	unsigned char outbuffer[2][2048];
};

}
