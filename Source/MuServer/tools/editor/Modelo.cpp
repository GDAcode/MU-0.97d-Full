// Modelo.cpp: .bmd, .OZJ / .OZT and the 0.97d client's model map.
//
// Origin (the client's reconstructed source, _publico_97d/Source/Client/Main/src):
//   - BMD::Open2 (ZzzBMD.cpp, 0x004413E0): "BMD" header + version; version 12 = content encrypted with
//     MapFileDecrypt (XOR with the 16-byte key and the chained byte 0x5E / +0x3D); 10 = no encryption. Then:
//     name (32), number of meshes, bones and actions (short), each mesh (vertices 0x10, normals 0x14,
//     coordinates 0x08, triangles of 64 bytes in the file of which the first 0x24 count, texture
//     name 32), the actions (number of frames, LockPositions and the positions) and the bones (Dummy; name,
//     parent and, per action, positions and rotations of each frame).
//   - TextureScriptParsing::parsingTScript (TextureScript.cpp): the "_RHSN" suffix of the texture name.
//   - LoadTextureJpg (ZzzTexture.cpp, 0x00524360): .OZJ = JPEG after 24 bytes; sides up to 256,
//     rounded to a power of 2, the image in the corner, line by line.
//   - LoadTextureTga (ZzzTexture.cpp, 0x005247F0): .OZT = 32-bit TGA after 4 bytes (width at
//     +16); rows from bottom to top become top to bottom, BGRA -> RGBA.
//   - OpenModelTextures (ZzzOpenData.cpp, 0x00500C50): the letter after the first dot decides TGA ('t')
//     or JPG; the path is "Data\" + folder + name up to the dot + "OZJ"/"OZT".
//   - OpenItemModels (0x00502920) and OpenPlayerModels (0x00501140), ZzzOpenData.cpp: which file goes in
//     each Models[]; AccessModel (0x00501080): "%s0%d.bmd" below 10, "%s%d.bmd" above.

#include "Modelo.h"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <objidl.h>
#include <shlwapi.h>

#include <algorithm>
namespace Gdiplus { using std::min; using std::max; }
#include <gdiplus.h>

#include <cstdio>
#include <cstring>

#pragma comment(lib, "shlwapi.lib")

namespace modelo {

namespace {

bool LeTudo(const std::wstring& caminho, std::vector<uint8_t>& dados)
{
	FILE* f = nullptr;
	if (_wfopen_s(&f, caminho.c_str(), L"rb") != 0 || !f)
		return false;
	fseek(f, 0, SEEK_END);
	const long n = ftell(f);
	fseek(f, 0, SEEK_SET);
	if (n <= 0 || n > (64 << 20))
	{
		fclose(f);
		return false;
	}
	dados.resize((size_t)n);
	const bool ok = fread(dados.data(), 1, dados.size(), f) == dados.size();
	fclose(f);
	return ok;
}

std::wstring Larga(const std::string& s)
{
	std::wstring w;
	for (char c : s)
		w += (wchar_t)(unsigned char)c;
	return w;
}

// Bounded reader: a truncated .bmd becomes an error, not a read outside the buffer.
struct Leitor
{
	const uint8_t* p;
	size_t n, i = 0;
	bool ok = true;
	bool Copia(void* dst, size_t k)
	{
		if (!ok || i + k > n)
		{
			ok = false;
			return false;
		}
		memcpy(dst, p + i, k);
		i += k;
		return true;
	}
	short Short() { short v = 0; Copia(&v, 2); return v; }
	uint8_t Byte() { uint8_t v = 0; Copia(&v, 1); return v; }
	void Pula(size_t k) { if (!ok || i + k > n) ok = false; else i += k; }
};

// TextureScriptParsing::parsingTScript: after the first "_", up to the dot, at most 4 letters of R H S N.
void Script(Malha& m)
{
	char nome[33] = {};
	memcpy(nome, m.arquivoTextura.c_str(), std::min<size_t>(32, m.arquivoTextura.size()));
	char* t = strchr(nome, '_');
	if (!t)
		return;
	char* ponto = strchr(t, '.');
	if (ponto)
		*ponto = 0;
	const int len = std::min(5, (int)strlen(t));
	if (strcspn(t, "RHSN") == 0)
		return;
	bool r = false, h = false, s = false, nb = false;
	for (int i = 1; i < len; ++i)
	{
		switch (t[i])
		{
		case 'R': r = true; break;
		case 'H': h = true; break;
		case 'S': s = true; break;
		case 'N': nb = true; break;
		default: return;	// m_bBeScript = false: no script
		}
	}
	m.script = (r || h || s || nb);
	m.sBright = r;
	m.sHidden = h;
	m.sStream = s;
	m.sNoneBlend = nb;
}

int Pot2(int v)
{
	int p = 1;
	while (p < v && p < 256)
		p <<= 1;
	return p;
}

std::string Num(const char* base, int i)
{
	char buf[64];
	if (i < 10)
		sprintf_s(buf, "%s0%d.bmd", base, i);
	else
		sprintf_s(buf, "%s%d.bmd", base, i);
	return buf;
}

} // namespace

// error: short technical reason in ASCII (goes to the log as it came).
bool CarregaBmd(const std::wstring& caminho, Bmd& b, std::string& erro)
{
	std::vector<uint8_t> dados;
	if (!LeTudo(caminho, dados))
	{
		erro = "open failed";
		return false;
	}
	if (dados.size() < 8 || dados[0] != 'B' || dados[1] != 'M' || dados[2] != 'D')
	{
		erro = "not a BMD file";
		return false;
	}
	b = Bmd();
	b.versao = (char)dados[3];
	std::vector<uint8_t> claro;
	size_t ini = 4;
	if (b.versao == 12)
	{
		long tam = 0;
		memcpy(&tam, &dados[4], 4);
		if (tam <= 0 || (size_t)tam > dados.size() - 8)
		{
			erro = "bad encrypted size";
			return false;
		}
		static const uint8_t kChave[16] = { 0xD1, 0x73, 0x52, 0xF6, 0xD2, 0x9A, 0xCB, 0x27, 0x3E, 0xAF, 0x59, 0x31, 0x37, 0xB3, 0xE7, 0xA2 };
		uint8_t k = 0x5E;
		claro.resize((size_t)tam);
		const uint8_t* src = &dados[8];
		for (long i = 0; i < tam; ++i)
		{
			claro[(size_t)i] = (uint8_t)((src[i] ^ kChave[i % 16]) - k);
			k = (uint8_t)(src[i] + 0x3D);
		}
		ini = 0;
	}
	const std::vector<uint8_t>& d = claro.empty() ? dados : claro;
	Leitor r{ d.data(), d.size() };
	r.i = ini;
	char nome[33] = {};
	r.Copia(nome, 32);
	b.nome = nome;
	const short nMalhas = r.Short(), nOssos = r.Short(), nAcoes = r.Short();
	if (!r.ok || nMalhas < 0 || nOssos < 0 || nAcoes < 0 || nMalhas > 256 || nOssos > 512)
	{
		erro = "bad header";
		return false;
	}
	b.numAcoes = nAcoes;
	b.malhas.resize(nMalhas);
	for (Malha& m : b.malhas)
	{
		const short nv = r.Short(), nn = r.Short(), nt = r.Short(), ntri = r.Short();
		m.textura = r.Short();
		if (!r.ok || nv < 0 || nn < 0 || nt < 0 || ntri < 0)
			break;
		m.vertices.resize(nv);
		for (Vertice& v : m.vertices)
		{
			uint8_t raw[16];
			r.Copia(raw, 16);
			memcpy(&v.no, raw, 2);
			memcpy(v.pos, raw + 4, 12);
		}
		m.normais.resize(nn);
		for (Normal& n : m.normais)
		{
			uint8_t raw[20];
			r.Copia(raw, 20);
			memcpy(&n.no, raw, 2);
			memcpy(n.normal, raw + 4, 12);
			memcpy(&n.bindVertex, raw + 16, 2);
		}
		m.texCoords.resize(nt);
		for (TexCoord& t : m.texCoords)
			r.Copia(&t, 8);
		m.triangulos.resize(ntri);
		for (Triangulo& t : m.triangulos)
		{
			// In the file each triangle is 64 bytes; Open2 copies the first 0x24.
			uint8_t raw[64];
			r.Copia(raw, 64);
			t.poligono = (char)raw[0];
			memcpy(t.vertice, raw + 2, 8);
			memcpy(t.normal, raw + 10, 8);
			memcpy(t.tex, raw + 18, 8);
		}
		char tex[33] = {};
		r.Copia(tex, 32);
		m.arquivoTextura = tex;
		Script(m);
	}
	std::vector<short> quadros(nAcoes > 0 ? nAcoes : 0);
	for (int a = 0; a < nAcoes && r.ok; ++a)
	{
		quadros[a] = r.Short();
		const bool lock = r.Byte() != 0;
		if (lock)
		{
			if (a == 0 && quadros[a] > 0)
			{
				r.Copia(b.acao0Pos0, 12);
				r.Pula(12 * (size_t)(quadros[a] - 1));
			}
			else
				r.Pula(12 * (size_t)quadros[a]);
		}
		if (a == 0)
			b.acao0LockPositions = lock;
	}
	b.ossos.resize(nOssos);
	for (Osso& o : b.ossos)
	{
		if (!r.ok)
			break;
		o.dummy = r.Byte() != 0;
		if (o.dummy)
			continue;
		r.Pula(32);
		o.pai = r.Short();
		for (int a = 0; a < nAcoes; ++a)
		{
			const size_t k = (size_t)std::max<short>(0, quadros[a]);
			if (a == 0 && k > 0)
			{
				// Positions of all the frames, then rotations: frame 0 of each.
				r.Copia(o.posicao, 12);
				r.Pula(12 * (k - 1));
				r.Copia(o.rotacao, 12);
				r.Pula(12 * (k - 1));
			}
			else
				r.Pula(24 * k);
		}
	}
	if (!r.ok)
	{
		erro = "truncated file";
		return false;
	}
	return true;
}

bool CarregaTextura(const std::wstring& pastaData, const std::string& relativo, Textura& t)
{
	// OpenModelTextures: the letter after the FIRST dot decides the format; the name goes up to the dot.
	const size_t ponto = relativo.find('.');
	const std::string base = ponto == std::string::npos ? relativo : relativo.substr(0, ponto + 1);
	const bool tga = ponto != std::string::npos && ponto + 1 < relativo.size() && tolower((unsigned char)relativo[ponto + 1]) == 't';
	const std::wstring caminho = pastaData + L"\\" + Larga(base) + (tga ? L"OZT" : L"OZJ");
	std::vector<uint8_t> d;
	if (!LeTudo(caminho, d))
		return false;
	t = Textura();
	if (tga)
	{
		if (d.size() < 22)
			return false;
		const short nx = *reinterpret_cast<short*>(&d[16]);
		const short ny = *reinterpret_cast<short*>(&d[18]);
		const char bits = (char)d[20];
		if (bits != 32 || nx > 256 || ny > 256 || nx <= 0 || ny <= 0)
			return false;
		if (d.size() < 22 + (size_t)nx * ny * 4)
			return false;
		t.largura = Pot2(nx);
		t.altura = Pot2(ny);
		t.componentes = 4;
		t.rgba.assign((size_t)t.largura * t.altura * 4, 0);
		size_t idx = 22;
		for (int y = 0; y < ny; ++y)
		{
			uint8_t* dst = &t.rgba[(size_t)(ny - 1 - y) * t.largura * 4];
			for (int x = 0; x < nx; ++x, idx += 4, dst += 4)
			{
				dst[0] = d[idx + 2];
				dst[1] = d[idx + 1];
				dst[2] = d[idx + 0];
				dst[3] = d[idx + 3];
			}
		}
		return true;
	}
	if (d.size() <= 24)
		return false;
	IStream* s = SHCreateMemStream(d.data() + 24, (UINT)(d.size() - 24));
	if (!s)
		return false;
	bool ok = false;
	{
		Gdiplus::Bitmap bmp(s);
		const int w = (int)bmp.GetWidth(), h = (int)bmp.GetHeight();
		if (bmp.GetLastStatus() == Gdiplus::Ok && w > 0 && h > 0 && w <= 256 && h <= 256)
		{
			t.largura = Pot2(w);
			t.altura = Pot2(h);
			t.componentes = 3;
			t.rgba.assign((size_t)t.largura * t.altura * 4, 0);
			for (size_t i = 3; i < t.rgba.size(); i += 4)
				t.rgba[i] = 255;
			Gdiplus::Rect rc(0, 0, w, h);
			Gdiplus::BitmapData bd;
			if (bmp.LockBits(&rc, Gdiplus::ImageLockModeRead, PixelFormat32bppARGB, &bd) == Gdiplus::Ok)
			{
				for (int y = 0; y < h; ++y)
				{
					const uint8_t* src = static_cast<const uint8_t*>(bd.Scan0) + (size_t)y * bd.Stride;
					uint8_t* dst = &t.rgba[(size_t)y * t.largura * 4];
					for (int x = 0; x < w; ++x)
					{
						dst[x * 4 + 0] = src[x * 4 + 2];
						dst[x * 4 + 1] = src[x * 4 + 1];
						dst[x * 4 + 2] = src[x * 4 + 0];
						dst[x * 4 + 3] = 255;
					}
				}
				bmp.UnlockBits(&bd);
				ok = true;
			}
		}
	}
	s->Release();
	return ok;
}

std::string ArquivoModelo(int m)
{
	const int g = (m - kModelItem) / 32, i = (m - kModelItem) % 32;
	if (m == kModelPlayer)
		return "Player\\Player.bmd";
	if (m < kModelItem)
		return "";
	// OpenItemModels (ZzzOpenData.cpp)
	switch (m)
	{
	case 0x217: return "Item\\Arrows01.bmd";		// MODEL_BOW + 7
	case 0x21F: return "Item\\Arrows02.bmd";		// MODEL_BOW + 15
	case 0x33A: return "Item\\Ring01.bmd";			// MODEL_HELPER + 10
	case 0x358: return "Item\\Antidote01.bmd";		// MODEL_POTION + 8
	case 0x359: return "Item\\Beer01.bmd";
	case 0x35A: return "Item\\Scroll01.bmd";
	case 0x35B: return "Item\\MagicBox01.bmd";
	case 0x35C: return "Item\\Event01.bmd";
	case 0x35D: return "Item\\Jewel01.bmd";
	case 0x35E: return "Item\\Jewel02.bmd";
	case 0x35F: return "Item\\Gold01.bmd";
	case 0x360: return "Item\\Jewel03.bmd";
	case 0x361: return "Item\\Devil00.bmd";
	case 0x362: return "Item\\Devil01.bmd";
	case 0x363: return "Item\\Devil02.bmd";
	case 0x364: return "Item\\Drink00.bmd";
	case 0x365: return "Item\\ConChip00.bmd";
	case 0x366: return "Item\\jewel22.bmd";			// MODEL_POTION + 22
	case 0x3B7: return "Item\\MagicBox02.bmd";
	case 0x3B8: return "Item\\MagicBox03.bmd";		// MODEL_EVENT + 5
	case 0x3B9: return "Item\\MagicBox05.bmd";		// MODEL_EVENT + 6
	case 0x3BA: return "Item\\Beer02.bmd";			// MODEL_EVENT + 7
	case 0x3BB: return "Item\\MagicBox06.bmd";		// MODEL_EVENT + 8
	case 0x3BC: return "Item\\MagicBox07.bmd";
	case 0x3BD: return "Item\\MagicBox08.bmd";
	case 0x3B3: return "Item\\Event02.bmd";
	case 0x3B4: return "Item\\Event03.bmd";
	case 0x340: return "Item\\EventBloodCastle00.bmd";
	case 0x341: return "Item\\EventBloodCastle01.bmd";
	case 0x342: return "Item\\EventBloodCastle02.bmd";
	case 0x3BE: return "Item\\EventBloodCastle03.bmd";
	case 0x33E: return "Item\\Quest04.bmd";			// MODEL_HELPER + 14
	case 0x33F: return "Item\\Quest05.bmd";
	case 0x31F: return "Item\\Jewel15.bmd";			// MODEL_WING + 15
	}
	switch (g)
	{
	case 0: return Num("Item\\Sword", i + 1);
	case 1: return i < 9 ? Num("Item\\Axe", i + 1) : "";
	case 2: return i < 15 ? Num("Item\\Mace", i + 1) : "";
	case 3: return i < 15 ? Num("Item\\Spear", i + 1) : "";
	case 4: return i < 8 ? Num("Item\\Bow", i + 1) : Num("Item\\CrossBow", i + 1);
	case 5: return i < 16 ? Num("Item\\Staff", i + 1) : "";
	case 6: return i < 20 ? Num("Item\\Shield", i + 1) : "";
	case 7: case 8: case 9: case 10: case 11:
	{
		// OpenPlayerModels: HelmMale / ArmorMale / PantMale / GloveMale / BootMale (i + 1), and the
		// elf ones at indices 10 to 14 (HelmElf (i - 9)...). Up to index 30.
		static const char* kMacho[5] = { "Player\\HelmMale", "Player\\ArmorMale", "Player\\PantMale", "Player\\GloveMale", "Player\\BootMale" };
		static const char* kElfo[5] = { "Player\\HelmElf", "Player\\ArmorElf", "Player\\PantElf", "Player\\GloveElf", "Player\\BootElf" };
		if (i > 30)
			return "";
		if (i >= 10 && i < 15)
			return Num(kElfo[g - 7], i - 9);
		return Num(kMacho[g - 7], i + 1);
	}
	case 12:
		if (i >= 7 && i <= 19)
			return Num("Item\\Gem", i - 6);		// MODEL_WING + 6 + i: Gem01..Gem13 (15 is Jewel15)
		return Num("Item\\Wing", i + 1);
	case 13:
		if (i < 4)
			return Num("Player\\Helper", i + 1);
		if (i == 8 || i == 9)
			return Num("Item\\Ring", i - 7);
		if (i == 12 || i == 13)
			return Num("Item\\Necklace", i - 11);
		return "";
	case 14:
		if (i < 7)
			return Num("Item\\Potion", i + 1);
		if (i >= 23 && i <= 26)
			return Num("Item\\Quest", i - 23);
		return "";
	case 15: return i < 16 ? Num("Item\\Book", i + 1) : "";
	}
	return "";
}

std::string PastaTexturas(int m)
{
	// OpenPlayerTextures opens the armor parts (0x270..0x30F) and Player.bmd in "Player\";
	// OpenItemTextures opens the rest in "Item\" (including the helpers 0x330..0x333, which come from Data\Player).
	const int g = (m - kModelItem) / 32;
	return (m == kModelPlayer || (m >= kModelItem && g >= 7 && g <= 11)) ? "Player\\" : "Item\\";
}

} // namespace modelo
