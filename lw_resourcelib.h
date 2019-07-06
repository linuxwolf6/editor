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
	class ResourceInfoMan
	{
	public:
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

			Record() :
				type(none),
				nativeInd(-1)
			{
			}
		};
		std::map<std::string, Record> m;

		explicit ResourceInfoMan(const UwefDoc::Document &uwefDoc);

		bool get(std::string name, Record &rec) const;

	private:
		void addNativeToIndex(const std::vector<std::string> &names, Record::Type type);

		void addExtToIndex(std::string path, const std::vector<std::string> &names, Record::Type type);
	};

	class ResourceMgr
	{
		ResourceInfoMan *infoman;
		std::map<std::string, lwlib::Img_t> m;
		std::map<std::string, lwlib::Img_t> captionM;

		lwlib::Img_t captionImg(const std::string &str);

	public:
		explicit ResourceMgr(ResourceInfoMan *infoman);

		lwlib::Img_t getTexture(const std::string &name);

		lwlib::Img_t getCaption(const std::string &text);
	};
}

#endif
