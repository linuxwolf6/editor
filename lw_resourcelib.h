#ifndef LW_RESOURCELIB_H
#define LW_RESOURCELIB_H

#include <string>
#include <vector>
#include <map>
#include "lw_img.h"

namespace UwefDoc
{
	class Document;
}

namespace ResourceLib
{
	using OldNum = int;

	class ResourceInfoMan
	{
	public:
		using ResId = unsigned int;

		using Dir4 = int;
		struct OldActorInfo
		{
			std::string resName;
			Dir4 dir;
			std::string actorName;
		};

		class Record
		{
		public:
			enum Type
			{
				none,
				texture,
				sprite,
			};

			std::string path;
			enum Type type;
			int nativeInd; // index to wall or sprite in native vswap
			ResId resId;

			Record() :
				type(none),
				nativeInd(-1),
				resId(0)
			{
			}
		};
		std::map<std::string, Record> m;
		std::map<ResId, std::string> resIdToNameMap;
		ResId runningResId;
		std::map<OldNum, OldActorInfo> oldNumToInfoMap;

		explicit ResourceInfoMan(const UwefDoc::Document &uwefDoc);

		bool get(std::string name, Record &rec) const;

	private:
		void addNativeToIndex(const std::vector<std::string> &names, Record::Type type);

		void addExtToIndex(std::string path, const std::vector<std::string> &names, Record::Type type);
	};

	namespace TexFormat
	{
		class Bits
		{
			int mask = 0;

		public:
			explicit Bits(int mask_) : mask(mask_)
			{
			}

			int operator&(const Bits &x) const
			{
				return mask & x.mask;
			}

			const Bits operator|(const Bits &x) const
			{
				return Bits(mask | x.mask);
			}

			bool operator<(const Bits &x) const
			{
				return mask < x.mask;
			}
		};

		using e = Bits;

		static const Bits TrueColor    (0x01);
		static const Bits Palettized   (0x02);
		static const Bits NoTranspose  (0x04);

		inline bool isTrueColor(Bits x)
		{
			return (x & TrueColor) != 0;
		}

		inline bool isPalettized(Bits x)
		{
			return (x & Palettized) != 0;
		}

		inline bool isNoTranspose(Bits x)
		{
			return (x & NoTranspose) != 0;
		}
	}

	class ResourceMgr
	{
		ResourceInfoMan *infoman;
		std::map<std::pair<std::string, TexFormat::e>, lwlib::Img_t> m;
		std::map<std::string, lwlib::Img_t> captionM;

		lwlib::Img_t captionImg(const std::string &str);

	public:
		std::map<ResourceInfoMan::ResId, uint8_t *> shapeM;

		explicit ResourceMgr(ResourceInfoMan *infoman);

		lwlib::Img_t getTexture(const std::string &name, TexFormat::e texFormat = TexFormat::TrueColor);

		lwlib::Img_t getCaption(const std::string &text);

		lwlib::Img_t getPalettizedTexture(const std::string &name)
		{
			return getTexture(name, TexFormat::Palettized);
		}

		ResourceInfoMan *getInfoman() { return infoman; }

		lwlib::Img_t getTextureForOldNum(OldNum oldnum, int &dirnum, TexFormat::e texFormat = TexFormat::TrueColor);
	};
}

#endif
