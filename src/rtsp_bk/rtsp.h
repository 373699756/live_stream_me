
#ifndef __RTSP_H__
#define __RTSP_H__


// #include "hi_common.h"
// #include "hi_comm_sys.h"
// #include "sample_comm.h"

#include "hi_comm_venc.h"

#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <netdb.h>
#include <sys/socket.h>

#include <sys/ioctl.h>
#include <fcntl.h> 
#include <pthread.h>
#include <sys/ipc.h> 
#include <sys/msg.h>
#include <netinet/if_ether.h>
#include <net/if.h>

#include <linux/if_ether.h>
#include <linux/sockios.h>
#include <netinet/in.h> 
#include <arpa/inet.h> 




#ifdef __cplusplus
#if __cplusplus
extern "C"{
#endif
#endif /* End of #ifdef __cplusplus */

#ifdef	RTSP_ENABLE

#include "list.h"
#if !defined(WIN32)
	#define __PACKED__        __attribute__ ((__packed__))
#else
	#define __PACKED__ 
#endif

typedef enum
{
	RTSP_VIDEO=0,
	RTSP_VIDEOSUB=1,
	RTSP_AUDIO=2,
	RTSP_YUV422=3,
	RTSP_RGB=4,
	RTSP_VIDEOPS=5,
	RTSP_VIDEOSUBPS=6
}enRTSP_MonBlockType;

struct _RTP_FIXED_HEADER
{
    /**//* byte 0 */
    unsigned char csrc_len:4;        /**//* expect 0 */
    unsigned char extension:1;        /**//* expect 1, see RTP_OP below */
    unsigned char padding:1;        /**//* expect 0 */
    unsigned char version:2;        /**//* expect 2 */
    /**//* byte 1 */
    unsigned char payload:7;        /**//* RTP_PAYLOAD_RTSP */
    unsigned char marker:1;        /**//* expect 1 */
    /**//* bytes 2, 3 */
    unsigned short seq_no;            
    /**//* bytes 4-7 */
    unsigned  long timestamp;        
    /**//* bytes 8-11 */
    unsigned long ssrc;            /**//* stream number is used here. */
} __PACKED__;

typedef struct _RTP_FIXED_HEADER RTP_FIXED_HEADER;

struct _NALU_HEADER
{
    //byte 0
	unsigned char TYPE:5;
    	unsigned char NRI:2;
	unsigned char F:1;    
	
}__PACKED__; /**//* 1 BYTES */

typedef struct _NALU_HEADER NALU_HEADER;

struct _FU_INDICATOR
{
    	//byte 0
    	unsigned char TYPE:5;
	unsigned char NRI:2; 
	unsigned char F:1;    
	
}__PACKED__; /**//* 1 BYTES */

typedef struct _FU_INDICATOR FU_INDICATOR;

struct _FU_HEADER
{
   	 //byte 0
    	unsigned char TYPE:5;
	unsigned char R:1;
	unsigned char E:1;
	unsigned char S:1;    
} __PACKED__; /**//* 1 BYTES */
typedef struct _FU_HEADER FU_HEADER;

struct _AU_HEADER
{
    //byte 0, 1
    unsigned short au_len;
    //byte 2,3
    unsigned  short frm_len:13;  
    unsigned char au_index:3;
} __PACKED__; /**//* 1 BYTES */
typedef struct _AU_HEADER AU_HEADER;





#define nalu_sent_len        1400
//#define nalu_sent_len        1400
#define RTP_H264                    96
#define RTP_AUDIO              97
#define MAX_RTSP_CLIENT       1
#define RTSP_SERVER_PORT      554
#define RTSP_RECV_SIZE        1024
#define RTSP_MAX_VID          (640*1024)
#define RTSP_MAX_AUD          (15*1024)

#define AU_HEADER_SIZE    4
#define PARAM_STRING_MAX        100



typedef unsigned short u_int16_t;
typedef unsigned char u_int8_t;
typedef u_int16_t portNumBits;
typedef u_int32_t netAddressBits;
typedef long long _int64;
#ifndef FALSE
#define FALSE 0
#endif
#ifndef TRUE
#define TRUE  1
#endif
#define AUDIO_RATE    8000
#define PACKET_BUFFER_END            (unsigned int)0x00000000


typedef struct 
{
	int startblock;//濠电姷鏁搁崑娑㈩敋椤撶喎鍨旈悗闈涙憸缁€濠囨煃瑜滈崜鐔煎蓟閺囥垹骞㈡俊銈傚亾闁哄棙鐟﹂妵鍕?寮撮?忓棛袦闂佺硶鏂侀崑鎾愁渻閵堝棗绗傞柣鎺炵畵瀹曪綀绠涘☉娆忊偓鐢告煥濠靛棝顎楀ù婊勭箞閺岋絾鎯旈?斿吋鐏堥梻鍥ь樀閺岋絽螣閻撳骸濡虹紒缁㈠幘閸嬫挾鎹㈠☉姘?鍏滃?炲??娴烽惁鍫ユ⒑鏉炴壆鍔嶉柟鐟版喘瀵?顐﹀箻缂佹ɑ娅㈤梺璺ㄥ櫐閹凤拷?
	int endblock;//濠电姷鏁搁崑娑㈩敋椤撶喎鍨旈悗闈涙憸缁€濠囨煃瑜滈崜鐔煎蓟閺囥垹骞㈡俊銈傚亾闁哄棛鍠撶槐鎺撴綇閵娿儲璇炲Δ鐘靛仦椤?鍥?鍩€椤掍胶鈯曢柨姘舵煟閵婏絽鐏叉慨濠冩そ瀹曨偊宕熼?愮喎浜剧紒瀣?锛曞ú顏呮櫜闁告侗浜濋悗濠氭⒑闂堟稓绠為柛濠冩礋閺屻劑濡堕崱鏇犵畾闂侀潧鐗嗛崐鍛婄?嶆ィ鍐╁仭婵犲﹤鍟?缁ㄥ?氭煙閸戙倖瀚?
	int BlockFileNum;//濠电姷鏁搁崑娑㈩敋椤撶喎鍨旈悗闈涙憸缁€濠囨煃瑜滈崜鐔煎蓟閺囥垹骞㈡俊銈傚亾闁哄棎鍨介弻鏇㈠炊閵娿儱顫掗悗娈垮枟閹告娊骞冨▎鎾崇?甸柟鐑樺焾濡?婵嗏攽閻樺灚鏆╅柛瀣?鐩?閹?褔宕卞☉娆忊偓鑸垫叏濡?鎸庣【婵?瑙勭叀閺屻劑鎮ら崒娑橆伓
	
}IDXFILEHEAD_INFO;//.IDX闂傚倸鍊风粈渚€骞栭?愶箑纾圭紒瀣?锛曞ú顏呮櫜闁告侗浜濋悗濠氭⒑闂堟稓绠為柛濠冪墵瀹曟洖顓兼径瀣?鍘遍梺鍝勬储閸斿本绂嶉弽顬″綊鎮╅懠顒€顣洪柤鎸庡姍閺屾盯濡烽?栨粌鍩屾繝鈷€鍕?绲婚棁澶岀棯椤撱垺鏁遍悗姘炬嫹

typedef struct 
{
	_int64 starttime;//濠电姷鏁搁崑娑㈩敋椤撶喎鍨旈悗闈涙憸缁€濠囨煃瑜滈崜鐔煎蓟閺囥垹骞㈡俊銈傚亾闁哄棙鐟﹂妵鍕?寮撮?忓棛袦闂佺硶鏂侀崑鎾愁渻閵堝棗绗傞柣鎺炵畵瀹曪綀绠涢幘顖涙杸濡炪倖鐗楃划宀勬倵绾惧檯ian
	_int64 endtime;//濠电姷鏁搁崑娑㈩敋椤撶喎鍨旈悗闈涙憸缁€濠囨煃瑜滈崜鐔煎蓟閺囥垹骞㈡俊銈傚亾闁哄棛鍠撶槐鎺撴綇閵娿儲璇炲Δ鐘靛仦椤?鍥?鍩€椤掍胶鈯曢柨姘舵煟椤?鎴炴畬hijian 
	int startblock;//濠电姷鏁搁崑娑㈩敋椤撶喎鍨旈悗闈涙憸缁€濠囨煃瑜滈崜鐔煎蓟閺囥垹骞㈡俊銈傚亾闁哄棙鐟﹂妵鍕?寮撮?忓棛袦闂佺硶鏂侀崑鎾愁渻閵堝棗绗傞柣鎺炵畵瀹曪綀绠涘☉娆忊偓鐢告煥濠靛棝顎楀ù婊勭箞閺岋絾鎯旈?斿吋鐏堥梻鍥ь樀閺岋絽螣閻撳骸濡虹紒缁㈠幘閸嬫挾鎹㈠☉姘?鍏滃?炲??娴烽惁鍫ユ⒑鏉炴壆鍔嶉柟鐟版喘瀵?顐﹀箻缂佹ɑ娅㈤梺璺ㄥ櫐閹凤拷?
	int endblock;//濠电姷鏁搁崑娑㈩敋椤撶喎鍨旈悗闈涙憸缁€濠囨煃瑜滈崜鐔煎蓟閺囥垹骞㈡俊銈傚亾闁哄棛鍠撶槐鎺撴綇閵娿儲璇炲Δ鐘靛仦椤?鍥?鍩€椤掍胶鈯曢柨姘舵煟閵婏絽鐏叉慨濠冩そ瀹曨偊宕熼?愮喎浜剧紒瀣?锛曞ú顏呮櫜闁告侗浜濋悗濠氭⒑闂堟稓绠為柛濠冩礋閺屻劑濡堕崱鏇犵畾闂侀潧鐗嗛崐鍛婄?嶆ィ鍐╁仭婵犲﹤鍟?缁ㄥ?氭煙閸戙倖瀚?
	int stampnum;//濠电姷鏁搁崑娑㈩敋椤撶喎鍨旈悗闈涙憸缁€濠囨煃瑜滈崜鐔煎蓟閺囥垹骞㈡俊銈傚亾闁哄棴绲块埀顒侇問閸ｎ噣宕抽敐鍛?鏆﹀┑鍌溓归崡鎶芥煟閺囩偛鈧?濠氬触瑜版帗鈷掑ù锝呮啞鐠愨剝銇勯妷锕€濮囬柍璇茬Ч瀵?鎾?濮€閻樺疇绶㈤梻浣虹帛閺屻劑宕ョ€ｎ喖鐤鹃柟闂寸劍閻撱儵鏌ｉ弴鐐测偓鍦?鈧?姘炬嫹?
}IDXFILEBLOCK_INFO;//.IDX闂傚倸鍊风粈渚€骞栭?愶箑纾圭紒瀣?锛曞ú顏呮櫜闁告侗浜濋悗濠氭⒑闂堟稓绠冲┑顕呭弮瀵?鎼佸籍閸?鐔哄幈闂婎偄娲︾粙鎺戔枍濠婂懐纾奸悹鍥у级椤ャ垽鏌＄仦璇插?傞柟顔哄€濆畷鎺戔槈濮楀棔绱??

typedef struct 
{
	int blockindex;//濠电姷鏁搁崑娑㈩敋椤撶喎鍨旈悗闈涙憸缁€濠囨煃瑜滈崜鐔煎蓟閺囥垹骞㈡俊銈傚亾闁哄棴绲鹃〃銉╂倷閼碱儷褔鏌涢埞鎯т壕婵＄偑鍊栫敮鎺斺偓姘煎墴楠炴垿宕奸弴鐔哄帾婵犵數濮寸换妯侯瀶椤曗偓閺岋絾鎯旈?斿吋鐏堥梻鍥ь樀閺岋絽螣閻撳骸濡虹紒缁㈠幘閸嬫挾鎹㈠☉姘?鍏滃?炲??娴烽惁鍫ユ⒑鏉炴壆鍔嶉柟鐟版喘瀵?顐﹀箻缂佹ɑ娅㈤梺璺ㄥ櫐閹凤拷?
	int pos;//濠电姷鏁搁崑娑㈩敋椤撶喎鍨旈悗闈涙憸缁€濠囨煃瑜滈崜鐔煎蓟閺囥垹骞㈡俊銈傚亾闁哄棛鍠栭弻鐔割槹鎼粹檧鏋呮繝纰夌磿閸忔﹢寮?閸屾粎椹抽悗锝庡€ｅ┑瀣?鈷掗柛灞捐壘閳ь剚鎮傚畷鎰板箹娴ｇ懓浠遍梺闈浥堥弲娑㈠及閵夆晜鐓欓弶鍫濆⒔閻ｉ亶鏌熼悷鎵?鍩ｉ柡灞炬礃缁绘繆绠涘☉娆樷偓宥夋⒑鐠囨彃鐦ㄩ柛鐘崇墵濠€渚€姊虹紒姗嗙劷闁稿簺鍊楀☉鐢告倷椤掑倻顔曠紒缁㈠弮椤ユ挾寮ч埀顒勬⒑鐠団€崇仩闁哥喐娼欓悾鐑芥偄绾拌鲸鏅滈梺绯曞墲椤忕兘濮€閵堝棌鎷洪柣鐘充航閸斿苯鈻嶉幇鐗堢厵闁告垯鍊栫€氾拷?
	_int64 time;//濠电姷鏁搁崑娑㈩敋椤撶喎鍨旈悗闈涙憸缁€濠囨煃瑜滈崜鐔煎蓟閺囥垹骞㈡俊銈傚亾闁哄棴绲块埀顒侇問閸ｎ噣宕抽敐鍛?鏆﹀┑鍌溓归崡鎶芥煟閺囩偛鈧?濠氬触瑜版帗鈷掑ù锝呮啞鐠愨剝銇勯妷锕€濮囬柍璇茬Ч瀵?鎾?鎮滈崱妯虹槣闂備胶枪閻?濂稿磻閻愬搫鐓曢柟鐑橆殕閸婂灚绻涢幋鐑嗕痪妞ゅ繐鐗婇崑鍌炴煕椤愮姴鍔滈柣鎾跺枛閺屾洘绻涢崹顔煎?庡?炪倕娴氭禍婵囩┍婵犲洦鍊烽柟缁樺坊閸嬫捇宕归?曞懏缍庨梺鐓庮潟閸婃劙宕戦幘缁樺仺闁谎勬?掗～澶岀矉閹烘?佹櫢闁跨噦鎷?
}IDXSTAMP_INFO;//.IDX闂傚倸鍊风粈渚€骞栭?愶箑纾圭紒瀣?锛曞ú顏呮櫜闁告侗浜濋悗濠氭⒑闂堟稓绠為柛濠冪墵瀹曟洖顓兼径瀣?鍘遍梺鍝勬储閸斿本鏅堕?栨稏浜滈敎濠氬炊閵娿垺瀚介梻浣呵归張顒€顫濋妸鈺佺?洪柣妯肩帛閻撴洟鏌嶉崫鍕?鈧?鎼佹倶閿斿墽纾肩€光偓閸曨亝鍠氶梺绯曟櫅鐎氭澘鐣峰Ο娆炬Ь缂備讲鍋撻柍褝鎷?

typedef struct 
{
	char filename[150];//濠电姷鏁搁崑娑㈩敋椤撶喎鍨旈悗闈涙憸缁€濠囨煃瑜滈崜鐔煎蓟閺囥垹骞㈡俊銈傚亾闁哄棴绲鹃〃銉╂倷閼碱儷褔鏌涢埞鎯т壕婵＄偑鍊栫敮鎺斺偓姘煎墴楠炴垿宕奸弴鐔哄帾婵犵數濮寸换妯侯瀶椤曗偓閺岋絾鎯旈?斿吋鐏堥梻鍥ь樀閺岋絽螣閻撳骸濡虹紒缁㈠幘閸嬫挾鎹㈠☉姘?鍏滃?炲??娴烽惁鍫ユ⒑鏉炴壆鍔嶉柟鐟版喘瀵?顐﹀箻缂佹ɑ娅㈤梺璺ㄥ櫐閹凤拷?
	int pos;//濠电姷鏁搁崑娑㈩敋椤撶喎鍨旈悗闈涙憸缁€濠囨煃瑜滈崜鐔煎蓟閺囥垹骞㈡俊銈傚亾闁哄棛鍠栭弻鐔割槹鎼粹檧鏋呮繝纰夌磿閸忔﹢寮?閸屾粎椹抽悗锝庡€ｅ┑瀣?鈷掗柛灞捐壘閳ь剚鎮傚畷鎰板箹娴ｇ懓浠遍梺闈浥堥弲娑㈠及閵夆晜鐓欓弶鍫濆⒔閻ｉ亶鏌熼悷鎵?鍩ｉ柡灞炬礃缁绘繆绠涘☉娆樷偓宥夋⒑鐠囨彃鐦ㄩ柛鐘崇墵濠€渚€姊虹紒姗嗙劷闁稿簺鍊楀☉鐢告倷椤掑倻顔曠紒缁㈠弮椤ユ挾寮ч埀顒勬⒑鐠団€崇仩闁哥喐娼欓悾鐑芥偄绾拌鲸鏅滈梺绯曞墲椤忕兘濮€閵堝棌鎷洪柣鐘充航閸斿苯鈻嶉幇鐗堢厵闁告垯鍊栫€氾拷?
	_int64 time;//濠电姷鏁搁崑娑㈩敋椤撶喎鍨旈悗闈涙憸缁€濠囨煃瑜滈崜鐔煎蓟閺囥垹骞㈡俊銈傚亾闁哄棴绲块埀顒侇問閸ｎ噣宕抽敐鍛?鏆﹀┑鍌溓归崡鎶芥煟閺囩偛鈧?濠氬触瑜版帗鈷掑ù锝呮啞鐠愨剝銇勯妷锕€濮囬柍璇茬Ч瀵?鎾?鎮滈崱妯虹槣闂備胶枪閻?濂稿磻閻愬搫鐓曢柟鐑橆殕閸婂灚绻涢幋鐑嗕痪妞ゅ繐鐗婇崑鍌炴煕椤愮姴鍔滈柣鎾跺枛閺屾洘绻涢崹顔煎?庡?炪倕娴氭禍婵囩┍婵犲洦鍊烽柟缁樺坊閸嬫捇宕归?曞懏缍庨梺鐓庮潟閸婃劙宕戦幘缁樺仺闁谎勬?掗～澶岀矉閹烘?佹櫢闁跨噦鎷?
}FILESTAMP_INFO;//.IDX闂傚倸鍊风粈渚€骞栭?愶箑纾圭紒瀣?锛曞ú顏呮櫜闁告侗浜濋悗濠氭⒑闂堟稓绠為柛濠冪墵瀹曟洖顓兼径瀣?鍘遍梺鍝勬储閸斿本鏅堕?栨稏浜滈敎濠氬炊閵娿垺瀚介梻浣呵归張顒€顫濋妸鈺佺?洪柣妯肩帛閻撴洟鏌嶉崫鍕?鈧?鎼佹倶閿斿墽纾肩€光偓閸曨亝鍠氶梺绯曟櫅鐎氭澘鐣峰Ο娆炬Ь缂備讲鍋撻柍褝鎷?

typedef struct 
{
	char channelid[9];
	_int64 starttime;//濠电姷鏁搁崑娑㈩敋椤撶喎鍨旈悗闈涙憸缁€濠囨煃瑜滈崜鐔煎蓟閺囥垹骞㈡俊銈傚亾闁哄棙鐟﹂妵鍕?寮撮?忓棛袦闂佺硶鏂侀崑鎾愁渻閵堝棗绗傞柣鎺炵畵瀹曪綀绠涢幘顖涙杸濡炪倖鐗楃划宀勬倵绾惧檯ian
	_int64 endtime;//濠电姷鏁搁崑娑㈩敋椤撶喎鍨旈悗闈涙憸缁€濠囨煃瑜滈崜鐔煎蓟閺囥垹骞㈡俊銈傚亾闁哄棛鍠撶槐鎺撴綇閵娿儲璇炲Δ鐘靛仦椤?鍥?鍩€椤掍胶鈯曢柨姘舵煟椤?鎴炴畬hijian 
	_int64 session;
	int		type;	//缂傚倸鍊搁崐椋庢?㈤敓鐘茬；濠㈣埖鍔﹂弫瀣?鎲搁弮鍫濈畺婵°倕鎳忛弲鎼佹煥閻曞倹瀚?
	int		encodetype;//缂傚倸鍊搁崐鎼佸磹閹间礁纾圭憸鐗堝笚閸嬪??绻濇繝鍌滃?涢柛瀣?顦扮换婵囩節閸屾粌顣洪梺鍛婂姀閸嬫捇姊绘担铏瑰笡闁瑰摜枪闇夊?炲??瀛╅崗婊堟煃瑜濋幏锟?;
}FIND_INFO;//.IDX闂傚倸鍊风粈渚€骞栭?愶箑纾圭紒瀣?锛曞ú顏呮櫜闁告侗浜濋悗濠氭⒑闂堟稓绠為柛濠冪墵瀹曟洖顓兼径瀣?鍘遍梺鍝勬储閸斿本鏅堕?栨稏浜滈敎濠氬炊閵娿垺瀚介梻浣呵归張顒€顫濋妸鈺佺?洪柣妯肩帛閻撴洟鏌嶉崫鍕?鈧?鎼佹倶閿斿墽纾肩€光偓閸曨亝鍠氶梺绯曟櫅鐎氭澘鐣峰Ο娆炬Ь缂備讲鍋撻柍褝鎷?

typedef enum
{
	RTP_UDP,
	RTP_TCP,
	RAW_UDP
}StreamingMode;


RTP_FIXED_HEADER  *rtp_hdr;
NALU_HEADER		  *nalu_hdr;
FU_INDICATOR	  *fu_ind;
FU_HEADER		  *fu_hdr;
AU_HEADER            *au_hdr;


extern char g_rtp_playload[20];//闂傚倷鑳堕崢褔鎮洪妸褏鐭欓柟瀛樼箘閺嗭箓鏌＄仦璇插姕闁搞倕娲?閺岋絽螣閻戞ɑ鍎撴繝纰夌磿缁旓拷726-32
extern int   g_audio_rate;//闂傚倷鑳堕崢褔鎮洪妸褏鐭欓柟瀛樼箘閺嗭箓鏌＄仦璇插姕闁搞倕娲?閺岋絽螣閻戞ɑ鍎撴繝纰樻?勯幏锟?8000

typedef enum
{
	RTSP_IDLE = 0,
	RTSP_CONNECTED = 1,
	RTSP_SENDING = 2,
}RTSP_STATUS;

typedef struct
{
	int  nVidLen;
	int  nAudLen;
	int bIsIFrm;
	int bWaitIFrm;
	int bIsFree;
	char vidBuf[RTSP_MAX_VID];
	char audBuf[RTSP_MAX_AUD];
}RTSP_PACK;

typedef struct
{
	int index;
	int socket;
	int reqchn;
	int seqnum;
	int seqnum2;
	unsigned int tsvid;
	unsigned int tsaud;
	int status;
	int sessionid;
	int rtpport[2];
	int rtcpport;
	char IP[20];
	char urlPre[PARAM_STRING_MAX];
}RTSP_CLIENT;

typedef struct
{
	int  vidLen;
	int  audLen;
	int  nFrameID;
	char vidBuf[RTSP_MAX_VID];
	char audBuf[RTSP_MAX_AUD];
}FRAME_PACK;
typedef struct
{
  int startcodeprefix_len;      //! 4 for parameter sets and first slice in picture, 3 for everything else (suggested)
  unsigned len;                 //! Length of the NAL unit (Excluding the start code, which does not belong to the NALU)
  unsigned max_size;            //! Nal Unit Buffer size
  int forbidden_bit;            //! should be always FALSE
  int nal_reference_idc;        //! NALU_PRIORITY_xxxx
  int nal_unit_type;            //! NALU_TYPE_xxxx
  char *buf;                    //! contains the first byte followed by the EBSP
  unsigned short lost_packets;  //! true, if packet loss is detected
} NALU_t;
extern int udpfd;
extern RTSP_CLIENT g_rtspClients[MAX_RTSP_CLIENT];
typedef struct _rtpbuf
{
	struct list_head list;
	HI_S32 len;
	char * buf;
}RTPbuf_s;
extern struct list_head RTPbuf_head;



extern void RtspServer_init(void);
extern void RtspServer_exit(void);

int AddFrameToRtspBuf(int nChanNum,enRTSP_MonBlockType eType, char * pData, unsigned int  nSize, unsigned int  nVidFrmNum,int bIFrm);

extern HI_S32 Hisi_Send_RTSP(VENC_STREAM_S *pstStream);
extern HI_S32 saveStream(VENC_STREAM_S *pstStream);
extern HI_VOID* vdRTPSendThread(HI_VOID *p);



#endif

#endif