#include "common.h"

#include "FileMgr.h"
#ifdef MORE_LANGUAGES
#include "Game.h"
#endif
#include "Frontend.h"
#include "Messages.h"
#include "Text.h"
#include "Timer.h"
#ifdef _WIN32
#include <windows.h>
#include <fstream>
#include <map>
#include <string>
#include <vector>

static wchar *KoreanText(const char *key)
{
	static bool loaded = false;
	static std::map<std::string, std::vector<wchar> > translations;
	if (!loaded) {
		loaded = true;
		std::string path = std::string(CFileMgr::GetRootDirName()) + "TEXT/korean.txt";
		std::ifstream input(path.c_str(), std::ios::binary);
		std::string line;
		while (std::getline(input, line)) {
			if (line.compare(0, 3, "\xEF\xBB\xBF") == 0) line.erase(0, 3);
			if (!line.empty() && line[line.size()-1] == '\r') line.erase(line.size()-1);
			if (line.empty() || line[0] == '#') continue;
			std::string entryKey;
			size_t start;
			if (line[0] == '[') {
				size_t close = line.find(']');
				if (close == std::string::npos || close < 2 || close > 16) continue;
				entryKey = line.substr(1, close - 1);
				start = close + 1;
				if (start < line.size() && (line[start] == ' ' || line[start] == '\t')) ++start;
			} else {
				size_t tab = line.find('\t');
				if (tab == std::string::npos || tab == 0 || tab > 15) continue;
				entryKey = line.substr(0, tab);
				size_t translation = line.find('\t', tab + 1);
				start = (translation == std::string::npos ? tab : translation) + 1;
			}
			const char *utf8 = line.c_str() + start;
			int count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8, -1, NULL, 0);
			if (count <= 1) continue;
			std::vector<wchar> &value = translations[entryKey];
			value.resize(count);
			MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8, -1, (WCHAR*)&value[0], count);
		}
	}
	std::map<std::string, std::vector<wchar> >::iterator it = translations.find(key);
	return it == translations.end() ? nil : &it->second[0];
}
#endif

wchar WideErrorString[25];

CText TheText;

CText::CText(void)
{
	encoding = 'e';
	bHasMissionTextOffsets = false;
	bIsMissionTextLoaded = false;
	memset(szMissionTableName, 0, sizeof(szMissionTableName));
	memset(WideErrorString, 0, sizeof(WideErrorString));
}

void
CText::Load(void)
{
	char filename[32];
	size_t offset;
	int file;
	bool tkey_loaded = false, tdat_loaded = false;
	ChunkHeader m_ChunkHeader;

	bIsMissionTextLoaded = false;
	bHasMissionTextOffsets = false;

	Unload();

	CFileMgr::SetDir("TEXT");
	switch(FrontEndMenuManager.m_PrefsLanguage){
#ifdef _WIN32
	case CMenuManager::LANGUAGE_KOREAN:
#endif
	case CMenuManager::LANGUAGE_AMERICAN:
#ifdef GTA_PS2
#ifdef GTA_PAL
		sprintf(filename, "ENGLISH.GXT");
#else
		sprintf(filename, "AMERICAN.GXT");
#endif
#else
		sprintf(filename, "AMERICAN.GXT");
#endif
		break;
	case CMenuManager::LANGUAGE_FRENCH:
		sprintf(filename, "FRENCH.GXT");
		break;
	case CMenuManager::LANGUAGE_GERMAN:
		sprintf(filename, "GERMAN.GXT");
		break;
	case CMenuManager::LANGUAGE_ITALIAN:
		sprintf(filename, "ITALIAN.GXT");
		break;
	case CMenuManager::LANGUAGE_SPANISH:
		sprintf(filename, "SPANISH.GXT");
		break;
#ifdef MORE_LANGUAGES
	case CMenuManager::LANGUAGE_POLISH:
		sprintf(filename, "POLISH.GXT");
		break;
	case CMenuManager::LANGUAGE_RUSSIAN:
		sprintf(filename, "RUSSIAN.GXT");
		break;
	case CMenuManager::LANGUAGE_JAPANESE:
		sprintf(filename, "JAPANESE.GXT");
		break;
	case CMenuManager::LANGUAGE_PORTUGUESE:
		sprintf(filename, "PORTUGUESE.GXT");
		break;
#endif
	}

	file = CFileMgr::OpenFile(filename, "rb");

	offset = 0;
	while (!tkey_loaded || !tdat_loaded) {
		ReadChunkHeader(&m_ChunkHeader, file, &offset);
		if (m_ChunkHeader.size != 0) {
			if (strncmp(m_ChunkHeader.magic, "TABL", 4) == 0) {
				MissionTextOffsets.Load(m_ChunkHeader.size, file, &offset, 0x58000);
				bHasMissionTextOffsets = true;
			} else if (strncmp(m_ChunkHeader.magic, "TKEY", 4) == 0) {
				this->keyArray.Load(m_ChunkHeader.size, file, &offset);
				tkey_loaded = true;
			} else if (strncmp(m_ChunkHeader.magic, "TDAT", 4) == 0) {
				this->data.Load(m_ChunkHeader.size, file, &offset);
				tdat_loaded = true;
			} else {
				CFileMgr::Seek(file, m_ChunkHeader.size, SEEK_CUR);
				offset += m_ChunkHeader.size;
			}
		}
	}

	keyArray.Update(data.chars);
	CFileMgr::CloseFile(file);
	CFileMgr::SetDir("");
}

void
CText::Unload(void)
{
	CMessages::ClearAllMessagesDisplayedByGame();
	keyArray.Unload();
	data.Unload();
	mission_keyArray.Unload();
	mission_data.Unload();
	bIsMissionTextLoaded = false;
	memset(szMissionTableName, 0, sizeof(szMissionTableName));
}

wchar*
CText::Get(const char *key)
{
#ifdef _WIN32
	if (strcmp(key, "HUDMENU") == 0)
		return (wchar *)(FrontEndMenuManager.m_PrefsLanguage == CMenuManager::LANGUAGE_KOREAN ? L"HUD \uc124\uc815" : L"HUD settings");
	if (strcmp(key, "SPEEDOM") == 0)
		return (wchar *)(FrontEndMenuManager.m_PrefsLanguage == CMenuManager::LANGUAGE_KOREAN ? L"\uc18d\ub3c4\uacc4" : L"Speedometer");
	if (strcmp(key, "HDBARS") == 0)
		return (wchar *)(FrontEndMenuManager.m_PrefsLanguage == CMenuManager::LANGUAGE_KOREAN ? L"\uccb4\ub825 \ubc0f \ubc29\uc5b4\uad6c \ubc14" : L"Health and armour bars");
	if (strcmp(key, "WPNSTR") == 0)
		return (wchar *)(FrontEndMenuManager.m_PrefsLanguage == CMenuManager::LANGUAGE_KOREAN ? L"\ubb34\uae30 \uc120\ud0dd \ud45c\uc2dc" : L"Weapon selection");
	if (strcmp(key, "RADSMTH") == 0)
		return (wchar *)(FrontEndMenuManager.m_PrefsLanguage == CMenuManager::LANGUAGE_KOREAN ? L"\ubbf8\ub2c8\ub9f5 \ubd80\ub4dc\ub7ec\uc6b4 \ud655\ub300" : L"Smooth radar zoom");
	if (strcmp(key, "SAVEMNU") == 0)
		return (wchar *)(FrontEndMenuManager.m_PrefsLanguage == CMenuManager::LANGUAGE_KOREAN ? L"\uc800\uc7a5 \uba54\ub274" : L"Save menu");
	if (strcmp(key, "SV_NOW") == 0)
		return (wchar *)(FrontEndMenuManager.m_PrefsLanguage == CMenuManager::LANGUAGE_KOREAN ? L"\uc800\uc7a5\ud558\uae30" : L"Save game");
	if (strcmp(key, "SV_BUSY") == 0)
		return (wchar *)(FrontEndMenuManager.m_PrefsLanguage == CMenuManager::LANGUAGE_KOREAN ? L"\ubbf8\uc158 \uc911\uc5d0\ub294 \uc800\uc7a5\ud560 \uc218 \uc5c6\uc2b5\ub2c8\ub2e4." : L"Cannot save during a mission.");
	if (strcmp(key, "ASV_ERR") == 0)
		return (wchar *)(FrontEndMenuManager.m_PrefsLanguage == CMenuManager::LANGUAGE_KOREAN ? L"\uc790\ub3d9 \uc800\uc7a5\uc744 \ubd88\ub7ec\uc62c \uc218 \uc5c6\uc2b5\ub2c8\ub2e4." : L"Could not load the autosave.");
	if (strcmp(key, "ASV_LD") == 0)
		return (wchar *)(FrontEndMenuManager.m_PrefsLanguage == CMenuManager::LANGUAGE_KOREAN ? L"\uc790\ub3d9 \uc800\uc7a5 \ubd88\ub7ec\uc624\uae30" : L"Load autosave");
	if (strcmp(key, "FEL_KOR") == 0) {
		static wchar koreanLabel[] = { 0xD55C, 0xAD6D, 0xC5B4, 0 };
		return koreanLabel;
	}
	static const struct { const char *key; const wchar_t *text; } korean[] = {
		{ "FEDS_TB", L"\ub4a4\ub85c" },
		{ "FEP_RES", L"\uacc4\uc18d\ud558\uae30" },
		{ "FEP_STG", L"\uac8c\uc784 \uc2dc\uc791" },
		{ "FEP_STA", L"\ud1b5\uacc4" },
		{ "FEP_BRI", L"\uc9c4\ud589 \uc0c1\ud669" },
		{ "FEP_OPT", L"\uc124\uc815" },
		{ "FEP_QUI", L"\uac8c\uc784 \uc885\ub8cc" },
		{ "FEO_CON", L"\uc870\uc791 \uc124\uc815" },
		{ "FEO_AUD", L"\uc18c\ub9ac \uc124\uc815" },
		{ "FEO_DIS", L"\ud654\uba74 \uc124\uc815" },
		{ "FEO_LAN", L"\uc5b8\uc5b4 \uc124\uc815" },
		{ "FEO_PLA", L"\ud50c\ub808\uc774\uc5b4 \uc124\uc815" },
		{ "FEH_STA", L"\ud1b5\uacc4" },
		{ "FEH_LOA", L"\ubd88\ub7ec\uc624\uae30" },
		{ "FEH_CON", L"\uc870\uc791" },
		{ "FEH_AUD", L"\uc18c\ub9ac" },
		{ "FEH_LAN", L"\uc5b8\uc5b4" },
		{ "FEH_SGA", L"\uc0c8 \uac8c\uc784 \uc2dc\uc791" },
		{ "FED_BRI", L"\ubc1d\uae30" },
		{ "FED_TRA", L"\uc794\uc0c1" },
		{ "FED_SUB", L"\uc790\ub9c9" },
		{ "FED_WIS", L"\uc640\uc774\ub4dc \uc2a4\ud06c\ub9b0" },
		{ "FED_POS", L"\ud654\uba74 \uc704\uce58" },
		{ "FED_RDR", L"\ub808\uc774\ub354" },
		{ "FED_HUD", L"\ud654\uba74 \uc815\ubcf4" },
		{ "MAP_LEG", L"\uc9c0\ub3c4 \ubc94\ub840" },
		{ "FEA_MUS", L"\uc74c\uc545 \uc74c\ub7c9" },
		{ "FEA_SFX", L"\ud6a8\uacfc\uc74c \uc74c\ub7c9" },
		{ "FEA_MPB", L"\uc74c\uc545 \uc99d\ud3ed" },
		{ "FEA_RSS", L"\ub77c\ub514\uc624 \ubc29\uc1a1\uad6d" },
		{ "FEA_NON", L"\ub77c\ub514\uc624 \ub044\uae30" },
		{ "FEA_EAR", L"\ud5e4\ub4dc\ud3f0" },
		{ "FEA_2SP", L"\uc2a4\ud53c\ucee4 2\uac1c" },
		{ "FET_DEF", L"\uae30\ubcf8\uac12 \ubcf5\uc6d0" },
		{ "FET_APP", L"\uc801\uc6a9" },
		{ "FET_SG", L"\uac8c\uc784 \uc800\uc7a5" },
		{ "FET_LG", L"\uac8c\uc784 \ubd88\ub7ec\uc624\uae30" },
		{ "FEC_CSU", L"\uc870\uc791 \uc124\uc815" },
		{ "FEC_RED", L"\ud0a4 \uc124\uc815" },
		{ "FEC_MOU", L"\ub9c8\uc6b0\uc2a4 \uc124\uc815" },
		{ "FEC_CWL", L"\uc774\uc804 \ubb34\uae30" },
		{ "FEC_CWR", L"\ub2e4\uc74c \ubb34\uae30" },
		{ "FEC_TAR", L"\uc870\uc900" },
		{ "FEC_MOV", L"\uc774\ub3d9" },
		{ "FEC_CAM", L"\uce74\uba54\ub77c \ubaa8\ub4dc" },
		{ "FEC_PAU", L"\uc77c\uc2dc \uc815\uc9c0" },
		{ "FEC_ENV", L"\ucc28\ub7c9 \ud0d1\uc2b9" },
		{ "FEC_JUM", L"\uc810\ud504" },
		{ "FEC_ATT", L"\uacf5\uaca9 \ub610\ub294 \ubc1c\uc0ac" },
		{ "FEC_RUN", L"\ub2ec\ub9ac\uae30" },
		{ "FEC_FPC", L"1\uc778\uce6d \uce74\uba54\ub77c" },
		{ "FEC_LL", L"\uc67c\ucabd \ubcf4\uae30" },
		{ "FEC_LB", L"\ub4a4 \ubcf4\uae30" },
		{ "FEC_LR", L"\uc624\ub978\ucabd \ubcf4\uae30" },
		{ "FEC_HOR", L"\uacbd\uc801" },
		{ "FEC_VES", L"\ucc28\ub7c9 \uc870\uc791" },
		{ "FEC_BRA", L"\ube0c\ub808\uc774\ud06c \ub610\ub294 \ud6c4\uc9c4" },
		{ "FEC_HAB", L"\ud578\ub4dc\ube0c\ub808\uc774\ud06c" },
		{ "FEC_ACC", L"\uac00\uc18d" },
		{ "FEC_VIB", L"\uc9c4\ub3d9" },
		{ "FEC_FIR", L"\ubc1c\uc0ac" },
		{ "FEC_NWE", L"\ub2e4\uc74c \ubb34\uae30" },
		{ "FEC_PWE", L"\uc774\uc804 \ubb34\uae30" },
		{ "FEC_FOR", L"\uc55e\uc73c\ub85c" },
		{ "FEC_BAC", L"\ub4a4\ub85c" },
		{ "FEC_LEF", L"\uc67c\ucabd" },
		{ "FEC_RIG", L"\uc624\ub978\ucabd" },
		{ "FEC_ZIN", L"\ud655\ub300" },
		{ "FEC_ZOT", L"\ucd95\uc18c" },
		{ "FEC_EEX", L"\ud0d1\uc2b9 \ubc0f \ud558\ucc28" },
		{ "FEC_RAD", L"\ub77c\ub514\uc624" },
		{ "FEC_SUB", L"\ubd80\uac00 \uc784\ubb34" },
		{ "FEC_CMR", L"\uce74\uba54\ub77c \uc804\ud658" },
		{ "FEC_JMP", L"\uc810\ud504" },
		{ "FEC_SPN", L"\uc804\ub825 \uc9c8\uc8fc" },
		{ "FEC_HND", L"\ud578\ub4dc\ube0c\ub808\uc774\ud06c" },
		{ "FEC_LOL", L"\uc67c\ucabd \ubcf4\uae30" },
		{ "FEC_LOR", L"\uc624\ub978\ucabd \ubcf4\uae30" },
		{ "FEC_NTR", L"\ub2e4\uc74c \ubaa9\ud45c" },
		{ "FEC_PTT", L"\uc774\uc804 \ubaa9\ud45c" },
		{ "FEC_LBA", L"\ub4a4 \ubcf4\uae30" },
		{ "FEC_CEN", L"\uce74\uba54\ub77c \uc911\uc559" },
		{ "FET_CFT", L"\ub3c4\ubcf4" },
		{ "FET_CCR", L"\ucc28\ub7c9" },
		{ "FET_CAC", L"\ub3d9\uc791" },
		{ "FESZ_LS", L"\ubd88\ub7ec\uc654\uc2b5\ub2c8\ub2e4." },
		{ "FES_SSC", L"\uc800\uc7a5\ud588\uc2b5\ub2c8\ub2e4. \ud655\uc778\uc744 \uc120\ud0dd\ud558\uc138\uc694." },
		{ "FES_DSC", L"\uc0ad\uc81c\ud588\uc2b5\ub2c8\ub2e4. \ud655\uc778\uc744 \uc120\ud0dd\ud558\uc138\uc694." },
		{ "FESZ_QL", L"\uc800\uc7a5\ud558\uc9c0 \uc54a\uc740 \uc9c4\ud589 \uc0c1\ud669\uc774 \uc0ac\ub77c\uc9d1\ub2c8\ub2e4. \ubd88\ub7ec\uc62c\uae4c\uc694?" },
		{ "FESZ_QD", L"\uc774 \uc800\uc7a5 \ud30c\uc77c\uc744 \uc0ad\uc81c\ud560\uae4c\uc694?" },
		{ "FESZ_QO", L"\uc774 \uc800\uc7a5 \ud30c\uc77c\uc744 \ub36e\uc5b4\uc4f8\uae4c\uc694?" },
		{ "FESZ_QZ", L"\uac8c\uc784\uc744 \uc800\uc7a5\ud560\uae4c\uc694?" },
		{ "FESZ_CA", L"\ucde8\uc18c" },
		{ "FES_SCG", L"\ud604\uc7ac \uac8c\uc784\uc744 \uc800\uc7a5\ud560\uae4c\uc694?" },
		{ "FES_LCG", L"\uac8c\uc784\uc744 \ubd88\ub7ec\uc640 \uacc4\uc18d\ud560\uae4c\uc694?" },
		{ "FEL_ENG", L"\uc601\uc5b4" },
		{ "FEL_FRE", L"\ud504\ub791\uc2a4\uc5b4" },
		{ "FEL_GER", L"\ub3c5\uc77c\uc5b4" },
		{ "FEL_ITA", L"\uc774\ud0c8\ub9ac\uc544\uc5b4" },
		{ "FEL_SPA", L"\uc2a4\ud398\uc778\uc5b4" },
		{ "FEM_LOW", L"\ub0ae\uc74c" },
		{ "FEM_MED", L"\ubcf4\ud1b5" },
		{ "FEM_HIG", L"\ub192\uc74c" },
		{ "FEM_AUT", L"\uc790\ub3d9" },
		{ "FEM_NON", L"\uc5c6\uc74c" },
		{ "FEM_PED", L"\ubcf4\ud589\uc790 \ubc00\ub3c4" },
		{ "FEM_CAR", L"\ucc28\ub7c9 \ubc00\ub3c4" },
		{ "FED_CLF", L"\uc0c9\uc0c1 \ud544\ud130" },
		{ "FED_MBL", L"\ubaa8\uc158 \ube14\ub7ec" },
		{ "FED_AAS", L"\uc548\ud2f0\uc568\ub9ac\uc5b4\uc2f1" },
		{ "FEM_CSB", L"\ucef7\uc2e0 \uac80\uc740 \uc5ec\ubc31" },
		{ "FEC_FRC", L"\uc790\uc720 \uce74\uba54\ub77c" },
		{ "FEM_ON", L"\ucf1c\uc9d0" },
		{ "FEM_OFF", L"\uaebc\uc9d0" },
		{ "FEM_YES", L"\uc608" },
		{ "FEM_NO", L"\uc544\ub2c8\uc694" },
		{ "FEM_OK", L"\ud655\uc778" },
		{ "FEM_MM", L"\uba54\uc778 \uba54\ub274" },
		{ "FET_OPT", L"\uc124\uc815" },
		{ "FET_CTL", L"\uc870\uc791 \uc124\uc815" },
		{ "FEM_LOD", L"\uc2dc\uc57c \uac70\ub9ac" },
		{ "FEM_VSC", L"\uc218\uc9c1 \ub3d9\uae30\ud654" },
		{ "FEM_FRM", L"\ud504\ub808\uc784 \uc81c\ud55c" },
		{ "FED_RES", L"\ud654\uba74 \ud574\uc0c1\ub3c4" },
		{ "FET_GFX", L"\uadf8\ub798\ud53d \uc124\uc815" },
		{ "FES_NGA", L"\uc0c8 \uac8c\uc784" },
		{ "FES_CAN", L"\ucde8\uc18c" },
		{ "FES_LOA", L"\ubd88\ub7ec\uc624\uae30" },
		{ "FES_DEL", L"\uc0ad\uc81c" },
		{ "FET_PAU", L"\uc77c\uc2dc \uc815\uc9c0" },
		{ "FET_QG", L"\uac8c\uc784 \uc885\ub8cc" },
		{ "FET_STS", L"\ud1b5\uacc4" },
		{ "FEM_RET", L"\ub3cc\uc544\uac00\uae30" },
		{ "FET_HRD", L"\uae30\ubcf8 \uc124\uc815\uc744 \ubcf5\uc6d0\ud588\uc2b5\ub2c8\ub2e4" },
		{ "FET_MIG", L"\uc88c\uc6b0 \ub610\ub294 \ub9c8\uc6b0\uc2a4 \ud720\ub85c \uc870\uc808" },
		{ "FEC_MSH", L"\ub9c8\uc6b0\uc2a4 \uac10\ub3c4" },
		{ "FEC_IVV", L"\ub9c8\uc6b0\uc2a4 \uc0c1\ud558 \ubc18\uc804" },
		{ "M_FAIL", L"\uc784\ubb34 \uc2e4\ud328" },
		{ "M_PASS", L"\uc784\ubb34 \uc131\uacf5! $~1~" },
		{ "DEAD", L"\uc0ac\ub9dd!" },
		{ "BUSTED", L"\uccb4\ud3ec!" },
		{ "NOMONEY", L"~g~\ub3c8\uc774 \ubd80\uc871\ud569\ub2c8\ub2e4!" },
		{ "IN_VEH", L"~g~\ucc28\ub7c9\uc73c\ub85c \ub3cc\uc544\uac00\uc138\uc694!" },
		{ "REWARD", L"\ubcf4\uc0c1 $~1~" },
	};
	if (FrontEndMenuManager.m_PrefsLanguage == CMenuManager::LANGUAGE_KOREAN) {
		uint8 globalFound = false;
#if defined (FIX_BUGS) || defined(FIX_BUGS_64)
		keyArray.Search(key, data.chars, &globalFound);
#else
		keyArray.Search(key, &globalFound);
#endif
		if (!globalFound && bIsMissionTextLoaded) {
			std::string missionKey = std::string(key) + ":" + szMissionTableName;
			wchar *translated = KoreanText(missionKey.c_str());
			if (translated) return translated;
		}
		wchar *translated = KoreanText(key);
		if (translated) return translated;
	}
	if (FrontEndMenuManager.m_PrefsLanguage == CMenuManager::LANGUAGE_KOREAN)
		for (unsigned i = 0; i < sizeof(korean)/sizeof(korean[0]); ++i)
			if (strcmp(key, korean[i].key) == 0)
				return (wchar*)korean[i].text;
#endif
	uint8 result = false;
#if defined (FIX_BUGS) || defined(FIX_BUGS_64)
	wchar *outstr = keyArray.Search(key, data.chars, &result);
#else
	wchar *outstr = keyArray.Search(key, &result);
#endif

	if (!result && bHasMissionTextOffsets && bIsMissionTextLoaded)
#if defined (FIX_BUGS) || defined(FIX_BUGS_64)
		outstr = mission_keyArray.Search(key, mission_data.chars, &result);
#else
		outstr = mission_keyArray.Search(key, &result);
#endif
	return outstr;
}

wchar UpperCaseTable[128] = {
	128, 129, 130, 131, 132, 133, 134, 135, 136, 137, 138,
	139, 140, 141, 142, 143, 144, 145, 146, 147, 148, 149,
	150, 128, 129, 130, 131, 132, 133, 134, 135, 136, 137,
	138, 139, 140, 141, 142, 143, 144, 145, 146, 147, 148,
	149, 173, 173, 175, 176, 177, 178, 179, 180, 181, 182,
	183, 184, 185, 186, 187, 188, 189, 190, 191, 192, 193,
	194, 195, 196, 197, 198, 199, 200, 201, 202, 203, 204,
	205, 206, 207, 208, 209, 210, 211, 212, 213, 214, 215,
	216, 217, 218, 219, 220, 221, 222, 223, 224, 225, 226,
	227, 228, 229, 230, 231, 232, 233, 234, 235, 236, 237,
	238, 239, 240, 241, 242, 243, 244, 245, 246, 247, 248,
	249, 250, 251, 252, 253, 254, 255
};

wchar FrenchUpperCaseTable[128] = {
	128, 129, 130, 131, 132, 133, 134, 135, 136, 137, 138,
	139, 140, 141, 142, 143, 144, 145, 146, 147, 148, 149,
	150, 65, 65, 65, 65, 132, 133, 69, 69, 69, 69, 73, 73,
	73, 73, 79, 79, 79, 79, 85, 85, 85, 85, 173, 173, 175,
	176, 177, 178, 179, 180, 181, 182, 183, 184, 185, 186,
	187, 188, 189, 190, 191, 192, 193, 194, 195, 196, 197,
	198, 199, 200, 201, 202, 203, 204, 205, 206, 207, 208,
	209, 210, 211, 212, 213, 214, 215, 216, 217, 218, 219,
	220, 221, 222, 223, 224, 225, 226, 227, 228, 229, 230,
	231, 232, 233, 234, 235, 236, 237, 238, 239, 240, 241,
	242, 243, 244, 245, 246, 247, 248, 249, 250, 251, 252,
	253, 254, 255
};

wchar
CText::GetUpperCase(wchar c)
{
	switch (encoding)
	{
	case 'e':
		if (c >= 'a' && c <= 'z')
			return c - 32;
		break;
	case 'f':
		if (c >= 'a' && c <= 'z')
			return c - 32;

		if (c >= 128 && c <= 255)
			return FrenchUpperCaseTable[c-128];
		break;
	case 'g':
	case 'i':
	case 's':
		if (c >= 'a' && c <= 'z')
			return c - 32;

		if (c >= 128 && c <= 255)
			return UpperCaseTable[c-128];
		break;
	default:
		break;
	}
	return c;
}

void
CText::UpperCase(wchar *s)
{
	while(*s){
		*s = GetUpperCase(*s);
		s++;
	}
}

void
CText::GetNameOfLoadedMissionText(char *outName)
{
	strcpy(outName, szMissionTableName);
}

void
CText::ReadChunkHeader(ChunkHeader *buf, int32 file, size_t *offset)
{
#ifdef THIS_IS_STUPID
	char *_buf = (char*)buf;
	for (int i = 0; i < sizeof(ChunkHeader); i++) {
		CFileMgr::Read(file, &_buf[i], 1);
		(*offset)++;
	}
#else
	// original code loops 8 times to read 1 byte with CFileMgr::Read, that's retarded
	CFileMgr::Read(file, (char*)buf, sizeof(ChunkHeader));
	*offset += sizeof(ChunkHeader);
#endif
}

void
CText::LoadMissionText(char *MissionTableName)
{
	char filename[32];
	CMessages::ClearAllMessagesDisplayedByGame();

	mission_keyArray.Unload();
	mission_data.Unload();

	bool search_result = false;
	int missionTableId = 0;

	for (missionTableId = 0; missionTableId < MissionTextOffsets.size; missionTableId++) {
		if (strncmp(MissionTextOffsets.data[missionTableId].szMissionName, MissionTableName, strlen(MissionTextOffsets.data[missionTableId].szMissionName)) == 0) {
			search_result = true;
			break;
		}
	}

	if (!search_result) {
		printf("CText::LoadMissionText - couldn't find %s", MissionTableName);
		return;
	}

	CFileMgr::SetDir("TEXT");
	switch (FrontEndMenuManager.m_PrefsLanguage) {
#ifdef _WIN32
	case CMenuManager::LANGUAGE_KOREAN:
#endif
	case CMenuManager::LANGUAGE_AMERICAN:
		sprintf(filename, "AMERICAN.GXT");
		break;
	case CMenuManager::LANGUAGE_FRENCH:
		sprintf(filename, "FRENCH.GXT");
		break;
	case CMenuManager::LANGUAGE_GERMAN:
		sprintf(filename, "GERMAN.GXT");
		break;
	case CMenuManager::LANGUAGE_ITALIAN:
		sprintf(filename, "ITALIAN.GXT");
		break;
	case CMenuManager::LANGUAGE_SPANISH:
		sprintf(filename, "SPANISH.GXT");
		break;
#ifdef MORE_LANGUAGES
	case CMenuManager::LANGUAGE_POLISH:
		sprintf(filename, "POLISH.GXT");
		break;
	case CMenuManager::LANGUAGE_RUSSIAN:
		sprintf(filename, "RUSSIAN.GXT");
		break;
	case CMenuManager::LANGUAGE_JAPANESE:
		sprintf(filename, "JAPANESE.GXT");
		break;
	case CMenuManager::LANGUAGE_PORTUGUESE:
		sprintf(filename, "PORTUGUESE.GXT");
		break;
#endif
	}
	CTimer::Suspend();
	int file = CFileMgr::OpenFile(filename, "rb");
	CFileMgr::Seek(file, MissionTextOffsets.data[missionTableId].offset, SEEK_SET);

	char TableCheck[8];
	CFileMgr::Read(file, TableCheck, 8);
	if (strncmp(TableCheck, MissionTableName, 8) != 0)
		printf("CText::LoadMissionText - expected to find %s in the text file", MissionTableName);

	bool tkey_loaded = false, tdat_loaded = false;
	ChunkHeader m_ChunkHeader;
	while (!tkey_loaded || !tdat_loaded) {
		size_t bytes_read = 0;
		ReadChunkHeader(&m_ChunkHeader, file, &bytes_read);
		if (m_ChunkHeader.size != 0) {
			if (strncmp(m_ChunkHeader.magic, "TKEY", 4) == 0) {
				size_t bytes_read = 0;
				mission_keyArray.Load(m_ChunkHeader.size, file, &bytes_read);
				tkey_loaded = true;
			} else if (strncmp(m_ChunkHeader.magic, "TDAT", 4) == 0) {
				size_t bytes_read = 0;
				mission_data.Load(m_ChunkHeader.size, file, &bytes_read);
				tdat_loaded = true;
			} else
				CFileMgr::Seek(file, m_ChunkHeader.size, SEEK_CUR);
		}
	}

	mission_keyArray.Update(mission_data.chars);
	CFileMgr::CloseFile(file);
	CTimer::Resume();
	CFileMgr::SetDir("");
	strcpy(szMissionTableName, MissionTableName);
	bIsMissionTextLoaded = true;
}


void
CKeyArray::Load(size_t length, int file, size_t* offset)
{
	char *rawbytes;

	// You can make numEntries size_t if you want to exceed 32-bit boundaries, everything else should be ready.
	numEntries = (int)(length / sizeof(CKeyEntry));
	entries = new CKeyEntry[numEntries];
	rawbytes = (char*)entries;

#ifdef THIS_IS_STUPID
	for (uint32 i = 0; i < length; i++) {
		CFileMgr::Read(file, &rawbytes[i], 1);
		(*offset)++;
	}
#else
	CFileMgr::Read(file, rawbytes, length);
	*offset += length;
#endif
}

void
CKeyArray::Unload(void)
{
	delete[] entries;
	entries = nil;
	numEntries = 0;
}

void
CKeyArray::Update(wchar *chars)
{
#if !defined(FIX_BUGS) && !defined(FIX_BUGS_64)
	int i;
	for(i = 0; i < numEntries; i++)
		entries[i].value = (wchar*)((uint8*)chars + (uintptr)entries[i].value);
#endif
}

CKeyEntry*
CKeyArray::BinarySearch(const char *key, CKeyEntry *entries, int16 low, int16 high)
{
	int mid;
	int diff;

	if(low > high)
		return nil;

	mid = (low + high)/2;
	diff = strcmp(key, entries[mid].key);
	if(diff == 0)
		return &entries[mid];
	if(diff < 0)
		return BinarySearch(key, entries, low, mid-1);
	if(diff > 0)
		return BinarySearch(key, entries, mid+1, high);
	return nil;
}

wchar*
#if defined (FIX_BUGS) || defined(FIX_BUGS_64)
CKeyArray::Search(const char *key, wchar *data, uint8 *result)
#else
CKeyArray::Search(const char *key, uint8 *result)
#endif
{
	CKeyEntry *found;
	char errstr[25];
	int i;

#if defined (FIX_BUGS) || defined(FIX_BUGS_64)
	found = BinarySearch(key, entries, 0, numEntries-1);
	if (found) {
		*result = true;
		return (wchar*)((uint8*)data + found->valueOffset);
	}
#else
	found = BinarySearch(key, entries, 0, numEntries-1);
	if (found) {
		*result = true;
		return found->value;
	}
#endif
	*result = false;
#ifdef MASTER
	sprintf(errstr, "");
#else
	sprintf(errstr, "%s missing", key);
#endif // MASTER
	for(i = 0; i < 25; i++)
		WideErrorString[i] = errstr[i];
	return WideErrorString;
}

void
CData::Load(size_t length, int file, size_t * offset)
{
	char *rawbytes;

	// You can make numChars size_t if you want to exceed 32-bit boundaries, everything else should be ready.
	numChars = (int)(length / sizeof(wchar));
	chars = new wchar[numChars];
	rawbytes = (char*)chars;

#ifdef THIS_IS_STUPID
	for(uint32 i = 0; i < length; i++){
		CFileMgr::Read(file, &rawbytes[i], 1);
		(*offset)++;
	}
#else
	CFileMgr::Read(file, rawbytes, length);
	*offset += length;
#endif
}

void
CData::Unload(void)
{
	delete[] chars;
	chars = nil;
	numChars = 0;
}

void
CMissionTextOffsets::Load(size_t table_size, int file, size_t *offset, int)
{
#ifdef THIS_IS_STUPID
	size_t num_of_entries = table_size / sizeof(CMissionTextOffsets::Entry);
	for (size_t mi = 0; mi < num_of_entries; mi++) {
		for (uint32 i = 0; i < sizeof(data[mi].szMissionName); i++) {
			CFileMgr::Read(file, &data[i].szMissionName[i], 1);
			(*offset)++;
		}
		char* _buf = (char*)&data[mi].offset;
		for (uint32 i = 0; i < sizeof(data[mi].offset); i++) {
			CFileMgr::Read(file, &_buf[i], 1);
			(*offset)++;
		}
	}
	size = (uint16)num_of_entries;
#else
	// not exact VC code but smaller and better :P

	// You can make this size_t if you want to exceed 32-bit boundaries, everything else should be ready.
	size = (uint16) (table_size / sizeof(CMissionTextOffsets::Entry));
	CFileMgr::Read(file, (char*)data, sizeof(CMissionTextOffsets::Entry) * size);
	*offset += sizeof(CMissionTextOffsets::Entry) * size;
#endif
}

char*
UnicodeToAscii(wchar *src)
{
	static char aStr[256];
	int len;
	for(len = 0; *src != '\0' && len < 256-1; len++, src++)
#ifdef MORE_LANGUAGES
		if(*src < 128 || ((CGame::russianGame || CGame::japaneseGame) && *src < 256))
#else
		if(*src < 128)
#endif
			aStr[len] = *src;
		// convert to CP1252
		else if(*src <= 131)
			aStr[len] = *src + 64;
		else if (*src <= 141)
			aStr[len] = *src + 66;
		else if (*src <= 145)
			aStr[len] = *src + 68;
		else if (*src <= 149)
			aStr[len] = *src + 71;
		else if (*src <= 154)
			aStr[len] = *src + 73;
		else if (*src <= 164)
			aStr[len] = *src + 75;
		else if (*src <= 168)
			aStr[len] = *src + 77;
		else if (*src <= 204)
			aStr[len] = *src + 80;
		else switch (*src) {
		case 205: aStr[len] = 209; break;
		case 206: aStr[len] = 241; break;
		case 207: aStr[len] = 191; break;
		default: aStr[len] = '#'; break;
		}
	aStr[len] = '\0';
	return aStr;
}

char*
UnicodeToAsciiForSaveLoad(wchar *src)
{
	static char aStr[256];
	int len;
	for(len = 0; *src != '\0' && len < 256; len++, src++)
		if(*src < 256)
			aStr[len] = *src;
		else
			aStr[len] = '#';
	aStr[len] = '\0';
	return aStr;
}

char*
UnicodeToAsciiForMemoryCard(wchar *src)
{
	static char aStr[256];
	int len;
	for(len = 0; *src != '\0' && len < 256; len++, src++)
		if(*src < 256)
			aStr[len] = *src;
		else
			aStr[len] = '#';
	aStr[len] = '\0';
	return aStr;
}

void
TextCopy(wchar *dst, const wchar *src)
{
	while((*dst++ = *src++) != '\0');
}
