// Read on the panel worker only. Publish a complete immutable snapshot; a
// partially copied file must not replace the last usable dictionary.
namespace sks::labels {
namespace fs=std::filesystem;
using namespace winrt::Windows::Data::Json;
inline void require(bool pass){if(!pass)throw std::runtime_error("name table");}
inline JsonObject openTable(const fs::path& file,size_t& bytes){
    auto n=fs::file_size(file);
    require(n>0&&n<=2*1024*1024&&n+bytes<=8*1024*1024&&!fs::is_symlink(file));
    bytes+=size_t(n);
    S data(size_t(n),'\0');std::ifstream f(file,std::ios::binary);
    require(bool(f.read(data.data(),n))&&f.peek()==EOF&&data.find('\0')==S::npos);
    std::string_view text=data;
    if(text.starts_with("\xef\xbb\xbf"))text.remove_prefix(3);
    return JsonObject::Parse(wide(text));
}
inline void readPairs(const JsonObject& pairs,std::map<W,Translation>& table,const W& category){
    for(auto pair:pairs){
        auto key=pair.Key(),value=pair.Value().GetString();
        if(key.empty()||value.empty())continue;
        require(key.size()<512&&value.size()<512&&table.size()<32768);
        W title(value);
        require(std::wstring_view(key).find_first_of(L"\r\n\t\0",0,4)==W::npos);
        require(title.find_first_of(L"\r\n\t\0",0,4)==W::npos);
        table[fold(utf(key))]={title,category};
    }
}
inline HMODULE moduleHandle{};
inline void builtinFile(Bank& bank){
    HRSRC entry=FindResourceW(moduleHandle,MAKEINTRESOURCEW(203),MAKEINTRESOURCEW(10));
    require(entry!=nullptr);
    auto len=SizeofResource(moduleHandle,entry);
    auto ptr=static_cast<const char*>(LockResource(LoadResource(moduleHandle,entry)));
    require(ptr&&len&&len<=2*1024*1024);
    std::string_view text(ptr,len);
    if(text.starts_with("\xef\xbb\xbf"))text.remove_prefix(3);
    auto doc=JsonObject::Parse(wide(text));
    require(!doc.HasKey(L"schema")||doc.GetNamedString(L"schema")==L"sks.labels/1");
    static const std::map<W,W> groups{
        {L"arkit",L"ARKit"},{L"mmd",L"MMD"},{L"sks_mmd",L"MMD"},{L"avatar_expr",L"表情"},
        {L"avatar_face",L"脸型"},{L"avatar_body",L"身体"},{L"avatar_cloth",L"服装"},
        {L"avatar_hair",L"头发"},{L"avatar_acc",L"饰品"},{L"avatar_other",L"其他"}};
    for(auto item:doc.GetNamedObject(L"sets")){
        auto it=groups.find(W(item.Key()));auto block=item.Value().GetObject();
        if(block.HasKey(L"labels"))readPairs(block.GetNamedObject(L"labels"),bank.builtin,it==groups.end()?W{}:it->second);
    }
    // Local additions stay independent of the upstream labels.json.
    for(const auto& rule:catalog::rules)if(rule.zh)
        bank.builtin.try_emplace(rule.exact?catalog::fold(rule.name,true):fold(rule.name),Translation{rule.zh,L"表情"});
}
inline void extraFiles(Bank& bank,const fs::path& dir,size_t& bytes){
    if(!fs::exists(dir))return;
    require(!fs::is_symlink(dir));std::vector<fs::path> paths;
    for(auto& f:fs::directory_iterator(dir)){
        if(!f.is_regular_file()||_wcsicmp(f.path().extension().c_str(),L".json"))continue;
        require(paths.size()<128);paths.push_back(f.path());
    }
    std::sort(paths.begin(),paths.end());
    for(auto& file:paths){
        auto doc=openTable(file,bytes);
        if(doc.HasKey(L"schema")&&doc.GetNamedString(L"schema")!=L"sks.names/1")continue;
        if(doc.HasKey(L"labels"))readPairs(doc.GetNamedObject(L"labels"),bank.extra,L"");
        if(doc.HasKey(L"sections"))for(auto item:doc.GetNamedArray(L"sections")){
            auto sec=item.GetObject();auto title=sec.GetNamedString(L"title"),key=sec.GetNamedString(L"before");
            require(title.size()<256&&key.size()<512&&bank.sections.size()<8192);
            require(std::wstring_view(key).find_first_of(L"\r\n\t\0",0,4)==W::npos&&
                    std::wstring_view(title).find_first_of(L"\r\n\t\0",0,4)==W::npos);
            if(!title.empty()&&!key.empty())bank.sections[fold(utf(key))]=W(title);
        }
    }
}
inline bool loadTables(const fs::path& home)noexcept{
    try{
        auto bank=std::make_shared<Bank>();
        size_t bytes=0;
        builtinFile(*bank);
        require(!bank->builtin.empty());

        try{
            extraFiles(*bank,home/L"mods/names",bytes);
            extraFiles(*bank,home/L"user/names",bytes);
        }catch(...){
            if(shared.load()->builtin.empty()&&!bank->builtin.empty()){
                bank->extra.clear();bank->sections.clear();shared.store(bank);
            }
            throw;
        }
        shared.store(bank);failed=false;return true;
    }catch(...){failed=true;return false;}
}
}
