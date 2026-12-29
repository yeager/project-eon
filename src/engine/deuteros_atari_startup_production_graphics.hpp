#pragma once

#include "engine/deuteros_atari_game_ram_vbl.hpp"
#include "engine/deuteros_atari_startup_planar_rle.hpp"
#include "engine/deuteros_atari_startup_text_commands.hpp"
#include "engine/deuteros_atari_startup_cursor.hpp"

namespace eon {

// Pixel writes of the first two $1cdb4 resource calls. The preceding
// palette service and the rest of the Production screen are separate.
struct AtariProductionGraphicsPrefixReceipt {
    std::uint32_t stop_before_address;
    std::size_t written_bytes;
};

struct AtariProductionTextReceipt {
    std::vector<AtariStartupTextByteWrite> writes;
    const char* label_id;
    std::uint32_t source;
    unsigned x,y,width,height;
};

class AtariStartupProductionGraphicsProjection {
public:
    // $20e72/$20c66, with the first team in the first bay or its
    // subsequent return to Production. The source scratch panel is copied
    // by $1d90a only after its text and tiles have been drawn.
    [[nodiscard]] static bool project_teams_panel(AtariReloadRam& ram) {
        if (ram.callback_pending_ || ram.selection_<1 || ram.selection_>3
            || !ram.read(0x16e40,4) || ram.long_at(0x16e40)!=0x71100
            || !ram.read(0x178e4,4) || ram.long_at(0x178e4)!=0x144cc
            || !ram.read(0x11e0a,2) || ram.word(0x11e0a)>1) return false;
        auto next=ram;
        constexpr const char* tables[]={
            "962294ca51a4cc1f51de1d20d2e930e7794d47e557cf6be95dc0f3c5795b7e11",
            "d66c348107e517e70ad71df7800e8e2437acf536410a0829c6636a9ed9390555",
            "579b9e1ea34e64fdfe9d0859d812718a7fef411a8e49b0b48c4d6d1dfa869c44"};
        constexpr const char* pointers[]={
            "6dad6dff54660cadb34e911213e9fdba9a5a47365dbffa7b707289f586e9ff04",
            "dd034bbb7fa96578fb3daacc26a5ab00968a07e3cc93b4b6a4ee7609394e3218",
            "39fd47ddacec9ce0f0a5397d7c528baa728ec2e58898da7cae2456a1397621df"};
        constexpr unsigned strings[3][4]={{0x15a8d,0x14f65,0x14ee6,0x14f72},
            {0x15bc1,0x1502f,0x14fb2,0x1503c},{0x15bf9,0x15037,0x14fbe,0x15044}};
        constexpr const char* hashes[3][4]={
            {"9f81df843364bebe28a258e4b0bfdba5761537d5051387669a9bb8dad51941c4",
             "e0571c542f77d809a3b58efe8a435199caefd5e2f8c65e8190e33b50f3b85591",
             "3a6a115d5d3a227b4a2198e8395d518b5a970fa2e245b1bef7b2407857d43534",
             "61fb43a04f583838f604d20591488b6a8a2485aa203788d8c0672e689c4a35aa"},
            {"700c7d542f719356f0a741965197e8e41651abf26740ce252efc047621bf32d5",
             "1d7aa0cb66a8bc3acedf9504d1e9de04c7773a263e8a803ceb65693e64c13460",
             "638d44bbad251a6853047d8427ee068eecb453985f85c4e41bd306e1ccebab5c",
             "ce006969bd0770b4ff42d571966f2694a4afa8a9614b8b6f385cab282ea84cca"},
            {"582e87a5ccb58e173cef45066fcbcd8af85c8e8189d7a8829b4ae675ff29c21c",
             "b1e862f6ee6b5b573787efd787510adbe276d209b41407b41be41b46d3d8a82d",
             "9f338eb6566620890142feb8fbe79b3c5d38eca8c8982ec9556c5fc670f18064",
             "689e727d6fa310bb6fb07ee5e3d8a449532e18d92c13a47da770ef178a811740"}};
        const auto lang=next.selection_-1;
        constexpr unsigned indices[]={0x134,0x92,0x83,0x93};
        if (!admit(next,0x20e72,0x100,"e61ab013ac469e2e24f705c709ae31fec3adc0b1647adb1d8fc49054cf6ccdfd")
            || !admit(next,0x21038,0x196,"d6a43cc8acb794bd111c96ca7103166050f669924bf2c1103f2ca2ff262d2d4c")
            || !admit(next,0x20f70,0xc6,"7d5d957173cd25027db28c4852bde6416cf85549ec1cc270fcd717a4cc3709ba")
            || !admit(next,0x1d90a,0x2e,"f3afd653f8c6bf5aad65b667cc4d1586ee5becb6602f4d8b6c27b5fe86a8de81")
            || !admit(next,0x1df02,0xae,"0d48223818a03d062dd9fc23da3b9361c34de616f4c27456583afbc2c4d6ab77")
            || !admit(next,0x1da64,12,"42dd38a3c88ec3d6b6f3b598af0c7d644cc7e86938b8f694c9b769b9e7c25fe0")
            || !admit(next,0x1dfb0,4,"df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119")
            || !admit(next,0x2ca8e,0x96,"e4acfff57840a8777b3a5580397224553df9b30f4679715a2ec5adce656360fd")
            || !admit(next,0x2d04a,4,"9315b3ee64db032bb47120d31d00c8f815347f9431ec0aaeac4775e814b20b9a")
            || !admit(next,0x4e5ca,972,"bc6b0330c1cfb2eb76a9ac49e1c4ab0f410af5a69302982ad58cfaf59042e596")
            || !admit(next,0x17b18,0x18,"49928151ba16d4d778fc25da6e56f22e55368e6631644cf00b2d2b34edacfd2a")
            || !admit(next,0x17968,0xec,"28432a945418f5a53975c8489df08da118c1cfff2f2cf5c89f7fdd4734750ccc")
            || !admit(next,0x17a68,0x44,"c4099f38e050b5af569f08c442f41f92449935d00a940ac4ba36fca8b3c25dc6")
            || !admit(next,0x17df2,0x18,"87f6568d4270e56cd6fd1e9487d5cd80fd10dfadd5dca5164575f2874133dfe9")
            || !admit(next,0x17b64,0x46,"fc2b20d987358c2a4fde84835327aea241bc2785e22704241cec31f6c99b25d9")
            || !admit(next,0x17ba0,0x92,"ce7b8130094465d86ac10f22355218b4d178434a71b77390b4ad9b3ab8bfc590")
            || !admit(next,0x173d6,0x300,"97c9f0ceaa5f01ee3fe922f3ab3e628b791600f1338f9da8e1d45fb99b8d6297")
            || !admit(next,0x17854,0x80,"b1b2d86ced14101641fe6e59b422bb7ac4ba44306a15c9e33b4397334dd349ee")
            || !admit(next,0x144cc,0x200,tables[lang])
            || !admit(next,0x14734,2,pointers[lang])) return false;
        for(unsigned i=0;i<4;++i)
            if (!admit(next,strings[lang][i],64,hashes[lang][i])
                || 0x144cc+static_cast<std::int16_t>(next.word(0x144cc+indices[i]*2))!=strings[lang][i])
                return false;
        if (!resource<22168>(next,{0x2c220,"d64d4e7823d1c53a65011a0755e1e6aef06595fe115a6497c38dc282df608325",
                0x2cf76,"df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119",
                0x2d2c6,5702,"1706546ef58367bb59590085ba172f6abf9dac4aceb9292a62593aaedfb63f0e",
                68,163,3,16,0,160,true})) return false;
        // $2ca8e draws the source number 35 from its font sheet.
        for(unsigned row=0;row<16;++row) for(unsigned col=0;col<3;++col)
            for(unsigned plane=0;plane<4;++plane) {
                const auto at=0x4e5caU+row*64+col*4+plane;
                next.store(0x71100+16*160+5*8+row*160+col*8+plane*2,
                    std::span(next.bytes_).subspan(at,1));
            }
        if (!resource<576>(next,{0x2c5ca,"ee501304400f41fe9e02bbd38e22abba5febb11460e7682b60b2a2aa465b2286",
                0x2d12e,"2fd2d6fb71e37073de8d68272870a0132a58be712faa00eea82d4b7f16df4ef6",
                0x5a3de,290,"944d0f66e57e51025384b8097ffacf9cb29c1118a1011be424ea46e1cf778a96",
                24,12,10,170,0,160,true})) return false;
        const auto text=[&](unsigned index) {
            const auto result=AtariStartupTextCommandProjection::string(
                next.bytes_,next.owned_,index,next.selection_);
            if (!result) return false;
            for(const auto& w:result->writes) next.store(w.address,std::span(&w.value,1));
            next.longword(0x178dc,result->cursor); next.longword(0x178e0,result->line_start);
            next.longword(0x178d4,result->foreground); next.longword(0x178d8,result->background);
            return true;
        };
        const std::array<std::uint8_t,1> direct{0},scratch{1};
        next.store(0x178f6,direct); next.store(0x178f4,direct);
        if (!text(0x134)) return false;
        next.store(0x178f6,scratch); next.longword(0x178fc,224); next.longword(0x17900,6720);
        // $20c66 selects descriptor $47, whose first word selects data $bc.
        if (!resource<12992>(next,{0x2c602,"53e7383c5e43c643d78e4aad073a9e0a83fe0c3ea62d90976fce81655be99b18",
                0x2d266,"a07f8d88508d2d593da957c2e6753a74a7b9fca078333f1ae1ca6ef910023f0c",
                0x6054e,6305,"6299164c7678ebc242eb73b868e58a5cc7209f74be40ca10db0be4c2b2901b2e",
                56,116,0,0,0x69400,224,true})) return false;
        // $21038 calls $1df02 with rectangle 7, after setting its width
        // to 112 and horizontal position to zero. The source colour table
        // supplies one byte for each of the four interleaved planes.
        if (!admit(next,0x1da64,12,"42dd38a3c88ec3d6b6f3b598af0c7d644cc7e86938b8f694c9b769b9e7c25fe0")
            || !admit(next,0x1dfb0,0x20,"61907e93a5ad8db09b111691c6cf4cb59caf77e28680430403ab5699790b477f"))
            return false;
        next.word_at(0x1da66,0); next.word_at(0x1da68,112);
        next.longword(0x178d8,0x1786c);
        next.longword(0x178d4,0x17854);
        for(unsigned row=0;row<112;++row) for(unsigned x=0;x<8;++x)
            for(unsigned plane=0;plane<4;++plane) {
                const auto color=next.bytes_[0x1dfbc+plane];
                next.store(0x69400+(8+row)*224+(x/2)*8+(x&1)+plane*2,std::span(&color,1));
            }
        next.word_at(0x2c5a4,32);
        if (!resource<128>(next,{0x2c5a0,"f39996e1eb47e067315780cd8f77ab5197bb6de63fe914ed672d3b37342c3cd0",
                0x2d222,"f7e3aa6e781b613e1d2014e67f5694286a2bd1b36c306d24448fd0343746fcc8",
                0x5f426,31,"1fc920bf9a6832020bd091c7b227f0b158ee73dbe99f772fa2552b09f81d3bc0",
                16,4,0,32,0x69400,224,true})) return false;
        for(unsigned row=0;row<4;++row) for(unsigned y:{60U,88U,116U})
            next.store(0x69400+y*224+row*224,std::span(next.bytes_).subspan(0x69400+32*224+row*224,32));
        next.word_at(0x2c5a4,116);
        const auto position=[&](unsigned x,unsigned y) {
            next.word_at(0x17a54,(x<<8)|y);
            next.longword(0x178dc,0x69400+y*896+(x/2)*8+(x&1));
        };
        position(0,2);
        if (next.word(0x11e0a)) {
            if (!next.read(0x117c2,8) || next.bytes_[0x117c2]!=0x41) return false;
            if (!text(0x92)) return false;
            position(0,4);
            if (!admit(next,0x17eb4,0xc0,"b92518836813874ff7e3be1f45c49c0787c3545a6481dbdbb39fb8591e9b95ee")
                || !admit(next,0x2bae4,1378,"5f4bbc34f1775e26524b96c8434dc3c905929a97cd88c8e2ec7322efb97879d6")
                || !admit(next,0x17e94,0x20,"c78110568cf04fe18f72181b38ac7b44f56649de55125f84a2e56f5cfaec5560"))
                return false;
            const auto name=std::int64_t(0x2bae4)+static_cast<std::int16_t>(
                next.word(0x2bae4+next.bytes_[0x117c3]*2));
            if (name<0x2bae4 || name>=0x2c046) return false;
            const auto glyph=[&](std::uint8_t ch) {
                const auto g=AtariStartupTextGlyphProjection::project(next.bytes_,next.owned_,ch);
                if (!g) return false;
                for(const auto& w:g->writes) next.store(w.address,std::span(&w.value,1));
                next.longword(0x178dc,g->next_cursor);
                return true;
            };
            unsigned alphabet=0; bool upper=true,ended=false;
            for(unsigned n=0;n<32;++n) {
                const auto byte=next.bytes_[name+n/2];
                const unsigned nibble=n&1 ? byte&15 : byte>>4;
                if (!nibble) { ended=true; break; }
                if (nibble==1) { alphabet^=1; continue; }
                auto ch=next.bytes_[0x17e94+alphabet*16+nibble];
                if (upper && ch!=32) ch-=32;
                upper=ch==32;
                if (!glyph(ch)) return false;
            }
            if (!ended) return false;
            position(0,6);
            unsigned number=next.bytes_[0x117c4];
            bool significant=false;
            for(unsigned divisor:{10000U,1000U,100U,10U,1U}) {
                const auto digit=number/divisor; number%=divisor;
                significant=significant || digit || divisor==1;
                if (!glyph(significant ? static_cast<std::uint8_t>('0'+digit) : ' ')) return false;
            }
            if (!text(0x83)) return false;
        } else {
            position(0,4);
            if (!text(0x93)) return false;
        }
        for(unsigned row:{11U,18U,25U}) {
            position(0,row);
            if (!text(0x93)) return false;
        }
        next.store(0x178f6,direct);
        for(unsigned row=0;row<116;++row) {
            const auto src=0x69400+row*224;
            if (!next.read(src,112)) return false;
            next.store(0x71100+0x20ab+row*160,std::span(next.bytes_).subspan(src,112));
        }
        ram=std::move(next);
        return true;
    }

    // $1c382/$1e772/$1d93e draw the Training panel. The second
    // resource is decoded into the source scratch buffer before the copy.
    [[nodiscard]] static bool project_training_panel(AtariReloadRam& ram) {
        if (ram.callback_pending_ || ram.selection_<1 || ram.selection_>3
            || !ram.read(0x16e40,4) || ram.long_at(0x16e40)!=0x71100
            || !ram.read(0x178e4,4) || ram.long_at(0x178e4)!=0x144cc) return false;
        auto next=ram;
        if (!admit(next,0x1c382,0xe0,"58d822b6f63a77855c1b60cf81ebadaa01b9749de0e91c6f53d6c9784197ccb3")
            || !admit(next,0x1e772,0x42,"c779e1108f498b7a88bd91c999db40a8748a9960fb4d68e54ffd067515656938")
            || !admit(next,0x1d93e,0x2e,"d758824cf911750492a57906c58d2004bad49beed14df122412c6d62698add02")
            || !admit(next,0x2cb88,0x36c,"10aa2dcbaaa33c9c8bdc1a6cfe996c55cc96822edb8f82147c0babd9e0993ba9")
            || !resource<22848>(next,{0x2c31c,"8c370f922c42a4129ca262f3d7f2216bd2c12e0f3a7b372523adac0e235b5156",
                0x2cf9e,"347c70339e7dc37e2b5d6679d5d7290261486ab21dd42a079b5c93be5b2c1ae5",
                0x318b6,10356,"5242c409d198dced9196d94e37de16df4351d2bf0a6ff8e9ef13825c9d9da1e5",
                68,168,3,16,0,160,true})
            || !resource<6864>(next,{0x2c32a,"1042302c66630c29184bb25561af813e832212dee1e32fea71a3cee2180a2f52",
                0x2cfa2,"7e9633bab7d4be14b4b969df362af6178e29d96d2f97d8cd630dd7188e35511e",
                0x3412a,5525,"1beed10a47bfd7903f4c86acac839957ea5e32bcecd1c4dba16bf1959627a7a1",
                44,78,0,0,0x69400,224,true})) return false;
        for (unsigned row=0;row<78;++row)
            next.store(0x71100+0x3a60+row*160,std::span(next.bytes_).subspan(0x69400+row*224,80));
        if (!project_training_numbers(next)) return false;
        ram=std::move(next);
        return true;
    }

    [[nodiscard]] static bool project_training_numbers(AtariReloadRam& ram) {
        if (ram.callback_pending_ || ram.selection_<1 || ram.selection_>3
            || !ram.read(0x16e40,4) || ram.long_at(0x16e40)!=0x71100
            || !ram.read(0x178e4,4) || ram.long_at(0x178e4)!=0x144cc) return false;
        auto next=ram;
        constexpr const char* tables[]={
            "962294ca51a4cc1f51de1d20d2e930e7794d47e557cf6be95dc0f3c5795b7e11",
            "d66c348107e517e70ad71df7800e8e2437acf536410a0829c6636a9ed9390555",
            "579b9e1ea34e64fdfe9d0859d812718a7fef411a8e49b0b48c4d6d1dfa869c44"};
        constexpr const char* strings[]={
            "20a4b322bc120b5bb43ef0a4e6b247b780c0e4e9cee9b7890e8eb55e09214b47",
            "16c6a3e48c64a44bab435203a5b832a8ae021c9bb68f4435797e3a0af8840e44",
            "b4fa8d80b05de3bc047b2235c4201ae07ec83b280919dffb7a959349ae7c60c9",
            "24cfc5490afceec568e5d91a080bd8f725c9bdd8a1ae4fbfad5b5f4ae8874269"};
        if (!admit(next,0x144cc,0x200,tables[next.selection_-1])
            || !admit(next,0x17b18,0x18,"49928151ba16d4d778fc25da6e56f22e55368e6631644cf00b2d2b34edacfd2a")
            || !admit(next,0x17968,0xec,"28432a945418f5a53975c8489df08da118c1cfff2f2cf5c89f7fdd4734750ccc")
            || !admit(next,0x17a68,0x44,"c4099f38e050b5af569f08c442f41f92449935d00a940ac4ba36fca8b3c25dc6")
            || !admit(next,0x17df2,0x18,"87f6568d4270e56cd6fd1e9487d5cd80fd10dfadd5dca5164575f2874133dfe9")
            || !admit(next,0x17b64,0x46,"fc2b20d987358c2a4fde84835327aea241bc2785e22704241cec31f6c99b25d9")
            || !admit(next,0x17ba0,0x92,"ce7b8130094465d86ac10f22355218b4d178434a71b77390b4ad9b3ab8bfc590")
            || !admit(next,0x173d6,0x300,"97c9f0ceaa5f01ee3fe922f3ab3e628b791600f1338f9da8e1d45fb99b8d6297")
            || !admit(next,0x17854,0x80,"b1b2d86ced14101641fe6e59b422bb7ac4ba44306a15c9e33b4397334dd349ee")
            || !admit(next,0x17e22,0x70,"a37600c292bcbbb7e48337613517f413c72790c78e9c181950e6f85ec91c2486")
            || !next.read(0x11d54,14)) return false;
        for (unsigned field=0;field<4;++field) {
            const auto index=34U+field;
            const auto address=std::int64_t(0x144cc)
                +static_cast<std::int16_t>(next.word(0x144cc+2*index));
            if (address<0 || address>0xfffff || !admit(next,static_cast<std::uint32_t>(address),8,strings[field]))
                return false;
            const auto text=AtariStartupTextCommandProjection::string(
                next.bytes_,next.owned_,static_cast<std::uint8_t>(index),next.selection_);
            if (!text || !text->writes.empty()) return false;
            next.longword(0x178dc,text->cursor); next.longword(0x178e0,text->line_start);
            next.longword(0x178d4,text->foreground); next.longword(0x178d8,text->background);
            unsigned number=field==0 ? next.long_at(0x11d54) : next.word(0x11d5a+field*2);
            const unsigned width=field==0 ? 4 : 3;
            unsigned divisor=field==0 ? 1000 : 100;
            if (number>=(divisor*10U)) return false;
            bool significant=false;
            for (unsigned i=0;i<width;++i,divisor/=10) {
                const auto digit=number/divisor;
                number%=divisor;
                significant=significant || digit!=0 || i+1==width;
                const auto glyph=AtariStartupTextGlyphProjection::project(next.bytes_,next.owned_,
                    static_cast<std::uint8_t>(significant ? '0'+digit : ' '));
                if (!glyph) return false;
                for (const auto& w:glyph->writes) next.store(w.address,std::span(&w.value,1));
                next.longword(0x178dc,glyph->next_cursor);
            }
        }
        const std::array<std::uint8_t,1> zero{0};
        next.store(0x17e0a,zero);
        ram=std::move(next);
        return true;
    }
    // $1cdb4 requests selector 1 before drawing. XBIOS retains the
    // updated palette table until VBL; this receipt does not display it.
    [[nodiscard]] static bool project_palette_request(AtariReloadRam& ram) {
        if (ram.callback_pending_ || !ram.read(0x1d208,2)
            || (ram.word(0x1d208)!=0 && !((ram.word(0x1d208)==13 || ram.word(0x1d208)==6)
                && ram.read(0x11dc6,2) && (ram.word(0x11dc6)==0
                    || (ram.word(0x1d208)==6 && ram.word(0x11dc6)==1))
                && ram.read(0x1a416,4) && ram.long_at(0x1a416)==0x197c0)))
            return false;
        auto next=ram;
        if (!admit(next,0x1cdb4,0xa,"6e4a436d520e21081a9eac678ffe1a4207a0bd7a3f046e7ca7721fd25d86596f")
            || !admit(next,0x2c0ee,0x3a,"091422193538e2c25f86749e3fa1c8948d66e856098be2779788a652fdc817b0")
            || !admit(next,0x2c0d8,16,"6c014c89abbc90a6e18d92cca238f2cc0987918516b2bc0d164da54f99182a3a")
            || !admit(next,0x2c060,6,"91fec772e4acec5bd4053a8d681bff44b40809da22080590424e5732855ba68b")
            || next.bytes_[0x2c0d9]!=1) return false;
        const std::array<std::uint8_t,1> selector{1};
        next.store(0x18884,selector);
        next.store(0x14484,std::span(next.bytes_).subspan(0x2c060,6));
        ram=std::move(next);
        return true;
    }

    // $78 clears a field. On the empty-record branch $4a then draws
    // the localized source word. Other record-dependent text is separate.
    [[nodiscard]] static std::optional<AtariProductionTextReceipt> project_empty_text(
        AtariReloadRam& ram) {
        if (ram.callback_pending_ || ram.selection_<1 || ram.selection_>3
            || !ram.read(0x11d1e,4) || ram.long_at(0x11d1e)!=0x11dc6
            || !ram.read(0x16e40,4) || ram.long_at(0x16e40)!=0x71100
            || !ram.read(0x178e4,4) || ram.long_at(0x178e4)!=0x144cc) return std::nullopt;
        auto next=ram;
        if ((!next.read(0x11dc6,4) && !admit(next,0x11dc6,4,
                "df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119"))
            || next.long_at(0x11dc6)!=0) return std::nullopt;
        constexpr const char* tables[]={
            "962294ca51a4cc1f51de1d20d2e930e7794d47e557cf6be95dc0f3c5795b7e11",
            "d66c348107e517e70ad71df7800e8e2437acf536410a0829c6636a9ed9390555",
            "579b9e1ea34e64fdfe9d0859d812718a7fef411a8e49b0b48c4d6d1dfa869c44"};
        constexpr std::uint32_t sources[]={0x14af5,0x14b3d,0x14b37};
        constexpr const char* strings[]={
            "559e443c79aaffcfa4fdc6bf3623dd5eb69ab0153896533511de9638e3dee985",
            "1923d07a55c3b51386b28eb992b6ea36ac255ef92c6cadf21754ca0ab7c4f6a7",
            "b3e03e4d213aa524b60f8e06e58afbc8b8fde8f04e9e1b56eaac845824f8fa43"};
        constexpr const char* labels[]={
            "deuteros.atari.production.none-en","deuteros.atari.production.none-fr",
            "deuteros.atari.production.none-de"};
        const auto i=next.selection_-1;
        constexpr std::uint32_t clears[]={0x14e56,0x14f05,0x14f1a};
        if (!admit(next,0x1cebc,0x20,"a55ebe158bb3fb5643e339b8e26ac6ce35c7fa58ab88b8c49bdfaec7a04a4897")
            || !admit(next,0x17a56,0x24,"db0a6165d146ea45e2f19d673c4038881057b8f8a34089166ad2cd3332032663")
            || !admit(next,0x17916,0x3c,"8d8ac5a200bbb655290de69fe2988e14463451260ea45d1f2bda1b13556276a1")
            || !admit(next,0x17b18,0x18,"49928151ba16d4d778fc25da6e56f22e55368e6631644cf00b2d2b34edacfd2a")
            || !admit(next,0x17968,0xec,"28432a945418f5a53975c8489df08da118c1cfff2f2cf5c89f7fdd4734750ccc")
            || !admit(next,0x17a68,0x44,"c4099f38e050b5af569f08c442f41f92449935d00a940ac4ba36fca8b3c25dc6")
            || !admit(next,0x17df2,0x18,"87f6568d4270e56cd6fd1e9487d5cd80fd10dfadd5dca5164575f2874133dfe9")
            || !admit(next,0x17b64,0x46,"fc2b20d987358c2a4fde84835327aea241bc2785e22704241cec31f6c99b25d9")
            || !admit(next,0x17ba0,0x92,"ce7b8130094465d86ac10f22355218b4d178434a71b77390b4ad9b3ab8bfc590")
            || !admit(next,0x173d6,0x300,"97c9f0ceaa5f01ee3fe922f3ab3e628b791600f1338f9da8e1d45fb99b8d6297")
            || !admit(next,0x17854,0x80,"b1b2d86ced14101641fe6e59b422bb7ac4ba44306a15c9e33b4397334dd349ee")
            || !admit(next,0x144cc,0x200,tables[i])
            || !admit(next,clears[i],19,"a81c032627505085cbc64d00120e03d98edeff29a823fd8dd90e3c5dfc36ed66")
            || !admit(next,sources[i],i==0 ? 9 : 6,strings[i])) return std::nullopt;
        const auto relative=[&](unsigned index) {
            return static_cast<std::uint32_t>(0x144cc
                + static_cast<std::int16_t>(next.word(0x144cc+index*2)));
        };
        if (relative(0x78)!=clears[i] || relative(0x4a)!=sources[i]) return std::nullopt;
        auto clear=AtariStartupTextCommandProjection::string(next.bytes_,next.owned_,0x78,next.selection_);
        if (!clear) return std::nullopt;
        const auto apply=[&](const AtariStartupTextCommandReceipt& text) {
            for(const auto& w:text.writes) next.store(w.address,std::span(&w.value,1));
            next.longword(0x178dc,text.cursor); next.longword(0x178e0,text.line_start);
            next.longword(0x178d4,text.foreground); next.longword(0x178d8,text.background);
        };
        apply(*clear);
        // $17a56 receives $1f27 and $17916 receives $0f00.
        next.word_at(0x17a54,0x1f27);
        next.longword(0x178dc,0x71100+39*640+15*8+1);
        next.longword(0x178d4,0x17854+15*8); next.longword(0x178d8,0x17854);
        auto label=AtariStartupTextCommandProjection::string(next.bytes_,next.owned_,0x4a,next.selection_);
        if (!label) return std::nullopt;
        apply(*label);
        clear->writes.insert(clear->writes.end(),label->writes.begin(),label->writes.end());
        AtariProductionTextReceipt receipt{std::move(clear->writes),labels[i],sources[i],248,156,
            i==0 ? 64U : 40U,8};
        ram=std::move(next);
        return receipt;
    }

    // The $1cde8 sprite is conditional on the current record's high bit.
    // This receipt covers only the observed clear-bit branch.
    [[nodiscard]] static bool project_initial_sprite(AtariReloadRam& ram) {
        if (ram.callback_pending_ || !ram.read(0x11d1e,4) || ram.long_at(0x11d1e)!=0x11dc6
            || !ram.read(0x16e40,4) || ram.long_at(0x16e40)!=0x71100) return false;
        auto next=ram;
        if (!admit(next,0x1cdd2,0x1e,"103655c8531bbce2ebc48d81888032f7731276a532e73318a7ab2a99ab544aaf")
            || !admit(next,0x2ca8e,0x96,"e4acfff57840a8777b3a5580397224553df9b30f4679715a2ec5adce656360fd")
            || !admit(next,0x2d04a,4,"9315b3ee64db032bb47120d31d00c8f815347f9431ec0aaeac4775e814b20b9a"))
            return false;
        if (!next.read(0x11dc6,2)
            ? !admit(next,0x11dc6,2,"96a296d224f285c67bee93c30f8a309157f0daa35dc5b87e410b78630a09cfc7")
            : bool(next.word(0x11dc6)&0x8000U)) return false;
        const auto bank=0x2d2c6U+next.long_at(0x2d04a)+4U;
        const auto source=bank+(0x2dU/10U)*12U+(0x2dU%10U)*0x400U;
        if (source!=0x4e5d6) return false;
        std::array<std::uint8_t,192> packed{};
        for(unsigned row=0;row<16;++row) {
            const auto at=source+row*64;
            if (at>next.bytes_.size() || 12>next.bytes_.size()-at) return false;
            std::copy_n(next.bytes_.begin()+at,12,packed.begin()+row*12);
            std::fill_n(next.owned_.begin()+at,12,1);
        }
        if (to_hex(sha256(packed))!="56446ff0a19e89cd82918cacf5d3830aa81343dee9f34d7495da76e13020e48c")
            return false;
        constexpr unsigned position=0x15a3, high=position>>8;
        constexpr auto destination=0x71100U+(high&0x7eU)*4U+(high&1U)+(position&255U)*160U;
        for(unsigned row=0;row<16;++row) {
            auto at=destination+row*160;
            for(unsigned col=0;col<3;++col) {
                for(unsigned plane=0;plane<4;++plane) {
                    const auto value=packed[row*12+col*4+plane];
                    next.store(at+plane*2,std::span(&value,1));
                }
                ++at;
                if (!(at&1U)) at+=6;
            }
        }
        ram=std::move(next);
        return true;
    }

    // After the initial sprite, $3e is the next source resource.
    [[nodiscard]] static bool project_next_resource(AtariReloadRam& ram) {
        if (ram.callback_pending_ || !ram.read(0x11d1e,4) || ram.long_at(0x11d1e)!=0x11dc6
            || !ram.read(0x16e40,4) || ram.long_at(0x16e40)!=0x71100) return false;
        auto next=ram;
        if (!admit(next,0x1cdd2,0x24,"c2db8d2e7b1b98d441145ca83e24c23206262733bc605d080c35d35be12667d8")
            || !resource<1856>(next,{0x2c584,"69532f23e8eb9238ca826d5ecd5adf3a55cbb986cae47e9635693febf22e04f0",
                0x2d21e,"32622dd35acf678d029d34dc161b289b3ed09127b0114fce548ecfe562d41084",
                0x5f07a,939,"aff52397d7cb6f789499453a7607e3ad72ada051bdd5c2cfc46fd2e770a7ad4d",
                32,29,12,153,0,160,false})) return false;
        ram=std::move(next);
        return true;
    }

    // $1cdf6 skips the optional effect on the observed zero flag. The
    // $1ccb4 pass has one active list entry in this initial state. Its
    // $1795e writer composites a glyph over the already drawn screen.
    [[nodiscard]] static bool project_record_marker(AtariReloadRam& ram) {
        if (ram.callback_pending_ || !ram.read(0x11d1e,4) || ram.long_at(0x11d1e)!=0x11dc6
            || !supported_record(ram)
            || !ram.read(0x16e40,4) || ram.long_at(0x16e40)!=0x71100
            || !ram.read(0x178f4,1) || ram.bytes_[0x178f4]
            || !ram.read(0x178f6,1) || ram.bytes_[0x178f6]
            || !ram.read(0x17904,8) || ram.long_at(0x17904)!=0x173d6
            || ram.long_at(0x17908)!=1) return false;
        auto next=ram;
        if (!admit(next,0x1cdf6,0x18,"758c88868805f01954742bd06dc19c0c0d056545b3581f3f1299708acd881c84")
            || !admit(next,0x1cf9f,1,"6e340b9cffb37a989ca544e6bb780a2c78901d3fb33738768511a30617afa01d")
            || !admit(next,0x1ce0e,0x24,"9d633b09a62d1e4493c851e91768f6e0a35e3e97b5f4e0116cf6507b845c6020")
            || !admit(next,0x1ccb4,0x80,"75154cecbbfb15c48d7548284c77919b457e63e8ea02f63b7839e38ee3525a27")
            || !admit(next,0x1cc74,2,"ac4436c33d10cbaa9630d9b3fb4126cae5aad8125350ef34d2c7d27ecc938b9c")
            || !admit(next,0x11e12,64,"1a2a07ea5731313c488cd126d0c118542516cf35a507f9e8ae4a81ea92e3f267")
            || !admit(next,0x11e7c,4,"c627357294a35a7d8640cf0b1592a88d95ce0162b5f648ec15bb1cdd8fd4dd60")
            || !admit(next,0x117ba,8,"af5570f5a1810b7af78caf4bc70a660f0df51e42baf91d4de5b2328de0e83dfc")
            || !admit(next,0x18be2,0x1a,"756379a2295dc115e9b6805d022bda4a17de319c5b073bbcc0c9cee97ec2865c")
            || !admit(next,0x17920,0x1a,"ef41d0bf9bb3970b1758a67a29df2de16442f4b840012be36cadabb6fefc9d1e")
            || !admit(next,0x17a56,0x12,"dc05504ec1a86304649447d99661a0b6f83b7056edb6f1dce55f9c3d424d7938")
            || !admit(next,0x17a68,0x44,"c4099f38e050b5af569f08c442f41f92449935d00a940ac4ba36fca8b3c25dc6")
            || !admit(next,0x1795e,0x10,"e834046063979e7c9e880e1d8baa5ca4336e805b0be2e85d70cbe86c1f236ad8")
            || !admit(next,0x17b64,0x46,"fc2b20d987358c2a4fde84835327aea241bc2785e22704241cec31f6c99b25d9")
            || !admit(next,0x17c32,0x7a,"5cc358df0269b3a46b7a2dfbdeeaa339af982020f0c856098e6260ecc6660b01")
            || !admit(next,0x173d6,0x300,"97c9f0ceaa5f01ee3fe922f3ab3e628b791600f1338f9da8e1d45fb99b8d6297")
            || !admit(next,0x17854,0x80,"b1b2d86ced14101641fe6e59b422bb7ac4ba44306a15c9e33b4397334dd349ee")
            || next.word(0x11e12)!=2 || next.word(0x1cc74)!=0x2305
            || next.bytes_[0x18be2]!=0x5b || next.bytes_[0x18be3]) return false;
        // $1cd12 compares the selected record's low three bits against
        // byte 3 of the active entry. Only the observed $d color is owned.
        if (next.bytes_[0x11e7f]!=1
            || (next.word(0x11dc6)==0 && next.bytes_[0x117ba])
            || (next.word(0x11dc6)==1 && (!next.read(0x117c2,8)
                || (next.bytes_[0x117c2]&7U)!=1))) return false;
        constexpr std::uint32_t cursor=0x71e09, foreground=0x178bc;
        for(unsigned row=0;row<8;++row) for(unsigned plane=0;plane<4;++plane) {
            const auto at=cursor+row*160+plane*2;
            if (!next.read(at,1)) return false;
            const auto mask=next.bytes_[0x173d6+(0x5b-0x20)*8+row];
            const auto value=static_cast<std::uint8_t>((next.bytes_[at]&~mask)
                | (next.bytes_[foreground+plane*2+1]&mask));
            next.store(at,std::span(&value,1));
        }
        next.word_at(0x17a54,0x2305);
        next.longword(0x178d4,foreground);
        next.longword(0x178dc,0x71e10);
        const std::array<std::uint8_t,1> mode{1};
        next.store(0x178f4,mode);
        ram=std::move(next);
        return true;
    }

    // On the observed empty record, $1ce32 selects $78 without a
    // second string. $2c8e8 decodes resource $3c and copies it to
    // the screen at an odd byte offset.
    [[nodiscard]] static bool project_record_clear_and_panel(AtariReloadRam& ram) {
        if (ram.callback_pending_ || ram.selection_<1 || ram.selection_>3
            || !ram.read(0x11d1e,4) || ram.long_at(0x11d1e)!=0x11dc6
            || !supported_record(ram)
            || !ram.read(0x16e40,4) || ram.long_at(0x16e40)!=0x71100
            || !ram.read(0x2c056,4) || ram.long_at(0x2c056)!=0x71100
            || !ram.read(0x178e4,4) || ram.long_at(0x178e4)!=0x144cc) return false;
        auto next=ram;
        constexpr const char* tables[]={
            "962294ca51a4cc1f51de1d20d2e930e7794d47e557cf6be95dc0f3c5795b7e11",
            "d66c348107e517e70ad71df7800e8e2437acf536410a0829c6636a9ed9390555",
            "579b9e1ea34e64fdfe9d0859d812718a7fef411a8e49b0b48c4d6d1dfa869c44"};
        constexpr const char* clears[]={
            "a81c032627505085cbc64d00120e03d98edeff29a823fd8dd90e3c5dfc36ed66",
            "a81c032627505085cbc64d00120e03d98edeff29a823fd8dd90e3c5dfc36ed66",
            "a81c032627505085cbc64d00120e03d98edeff29a823fd8dd90e3c5dfc36ed66"};
        constexpr std::uint32_t positions[]={0x14e56,0x14f05,0x14f1a};
        const auto i=next.selection_-1;
        if (!admit(next,0x1ce2e,0x2e,"4696748744d38ebccc812c96ca67dad782b37f7c4276508aa3479047c414110b")
            || !admit(next,0x2c8e8,0xb2,"d0ce2edb1b105f0eb7442bf7e928afefb8f307e0aed44f974d0534a54504bccf")
            || !admit(next,0x2cb88,0x36c,"10aa2dcbaaa33c9c8bdc1a6cfe996c55cc96822edb8f82147c0babd9e0993ba9")
            || !admit(next,0x17a56,0x24,"db0a6165d146ea45e2f19d673c4038881057b8f8a34089166ad2cd3332032663")
            || !admit(next,0x17b18,0x18,"49928151ba16d4d778fc25da6e56f22e55368e6631644cf00b2d2b34edacfd2a")
            || !admit(next,0x17968,0xec,"28432a945418f5a53975c8489df08da118c1cfff2f2cf5c89f7fdd4734750ccc")
            || !admit(next,0x17df2,0x18,"87f6568d4270e56cd6fd1e9487d5cd80fd10dfadd5dca5164575f2874133dfe9")
            || !admit(next,0x17b64,0x46,"fc2b20d987358c2a4fde84835327aea241bc2785e22704241cec31f6c99b25d9")
            || !admit(next,0x17ba0,0x92,"ce7b8130094465d86ac10f22355218b4d178434a71b77390b4ad9b3ab8bfc590")
            || !admit(next,0x173d6,0x300,"97c9f0ceaa5f01ee3fe922f3ab3e628b791600f1338f9da8e1d45fb99b8d6297")
            || !admit(next,0x17854,0x80,"b1b2d86ced14101641fe6e59b422bb7ac4ba44306a15c9e33b4397334dd349ee")
            || !admit(next,0x144cc,0x200,tables[i])
            || !admit(next,positions[i],19,clears[i])) return false;
        if (static_cast<std::uint32_t>(0x144cc+static_cast<std::int16_t>(next.word(0x144cc+0x78*2)))!=positions[i])
            return false;
        const auto clear=AtariStartupTextCommandProjection::string(
            next.bytes_,next.owned_,0x78,next.selection_);
        if (!clear) return false;
        for(const auto& w:clear->writes) next.store(w.address,std::span(&w.value,1));
        next.longword(0x178dc,clear->cursor); next.longword(0x178e0,clear->line_start);
        next.longword(0x178d4,clear->foreground); next.longword(0x178d8,clear->background);
        const std::array<std::uint8_t,1> direct{0}; next.store(0x178f4,direct);
        if (!resource<1104>(next,{0x2c568,"8c71574e1ef92a0931ac4c1408798db6cb3d5d3bc36e157e7331e2ac9f2ef1df",
                0x2d0aa,"d385d68b3fa7080f706f10a0fedd5cc04f03740cfc3ea76c38e795a7eb1c6ecf",
                0x5772e,743,"7196d081d404ecc75c09aaf1637325f62f4f8ecdfd9d7bb10f28870c6b8ba315",
                12,46,0,0,0x69400,224,true})) return false;
        for(unsigned row=0;row<46;++row) for(unsigned group=0;group<3;++group)
            for(unsigned byte=0;byte<8;++byte) {
                const auto source=0x69400+row*224+group*8+(byte%4)*2+byte/4;
                const auto dest=0x73301+row*160+group*8+(byte/4)*7+(byte%4)*2;
                const auto value=next.bytes_[source];
                next.store(dest,std::span(&value,1));
            }
        ram=std::move(next);
        return true;
    }

    // The empty record takes $1cebc, which rewrites descriptor $44.
    // $1cedc then positions the text cursor and selects colors $f00.
    [[nodiscard]] static bool project_default_panel(AtariReloadRam& ram) {
        if (ram.callback_pending_ || !ram.read(0x11d1e,4) || ram.long_at(0x11d1e)!=0x11dc6
            || !supported_record(ram)
            || !ram.read(0x16e40,4) || ram.long_at(0x16e40)!=0x71100) return false;
        auto next=ram;
        if (!admit(next,0x1ce5c,0x94,"29219bcb7d35af950d6d929af7a8e2ae87eb671a1b72b3d3a5ff95c6fa1b6302")
            || !admit(next,0x17a56,0x12,"dc05504ec1a86304649447d99661a0b6f83b7056edb6f1dce55f9c3d424d7938")
            || !admit(next,0x17916,0x28,"47188eb38da03989ea04bcd7067c050e7372f99ee25f2f65ce694a5574da5fa9")
            || !prepare_default_descriptor(next)
            || !resource<1536>(next,{0x2c5d8,"1d646573b84bd14ddf9565cf086c5c6f715f1f9e98db79abb564831c6ea1c540",
                0x2d13e,"e12e2788145e23f562d22f97696ec488ff622528811245fa7ebc5d79d2dfdb76",
                0x5adda,1074,"fa45eac94f96957d5d05dede448561adbf6cba617867fb59d1f503a31ca73a23",
                16,48,4,44,0,160,true})) return false;
        next.word_at(0x17a54,0x1f27);
        next.longword(0x178dc,0x71100+39*640+15*8+1);
        next.longword(0x178d4,0x178cc); next.longword(0x178d8,0x17854);
        ram=std::move(next);
        return true;
    }

    // The zero record at $1cef2 draws string $4a and returns. Its source
    // language and presentation key remain distinct from the original bytes.
    [[nodiscard]] static std::optional<AtariProductionTextReceipt> project_occupied_label(
        AtariReloadRam& ram) {
        if (ram.callback_pending_ || ram.selection_<1 || ram.selection_>3
            || !supported_record(ram) || ram.word(0x11dc6)!=1
            || !ram.read(0x117c2,8) || ram.bytes_[0x117c2]!=0x41
            || !ram.bytes_[0x117c3] || ram.bytes_[0x117c3]>=170
            || !ram.read(0x178dc,4) || ram.long_at(0x178dc)!=0x772f9) return std::nullopt;
        auto next=ram;
        constexpr const char* tables[]={
            "962294ca51a4cc1f51de1d20d2e930e7794d47e557cf6be95dc0f3c5795b7e11",
            "d66c348107e517e70ad71df7800e8e2437acf536410a0829c6636a9ed9390555",
            "579b9e1ea34e64fdfe9d0859d812718a7fef411a8e49b0b48c4d6d1dfa869c44"};
        constexpr std::uint32_t sources[]={0x14b30,0x14b78,0x14b72};
        constexpr const char* strings[]={
            "6948498fc0ad4af91343ef727daa3c7bcb3d0cb700c4a19257db81b9dc04dd29",
            "022b5da3d034879043037b6465082f3bcbd5ca2565266d28e5174a7398452b6c",
            "501c3e5ba7b1f4177beb5c79558a4d65d249482e86dd048be7a9632dd6f31875"};
        constexpr const char* labels[]={
            "deuteros.atari.production.apprentice-en","deuteros.atari.production.apprentice-fr",
            "deuteros.atari.production.apprentice-de"};
        const auto i=next.selection_-1;
        if (!admit(next,0x1cef0,0x62,"7b74d4604732fc7a56ed769e7ab0933da7e32766681565440bfc9992e6df504c")
            || !admit(next,0x1c23c,0xe,"7d62caff9c10547818e0fb360f716617c9c4142973070b6f61ecb4586f5d18ff")
            || !admit(next,0x17eb4,0xc0,"b92518836813874ff7e3be1f45c49c0787c3545a6481dbdbb39fb8591e9b95ee")
            || !admit(next,0x2bae4,1378,"5f4bbc34f1775e26524b96c8434dc3c905929a97cd88c8e2ec7322efb97879d6")
            || !admit(next,0x17e94,0x20,"c78110568cf04fe18f72181b38ac7b44f56649de55125f84a2e56f5cfaec5560")
            || !admit(next,0x144cc,0x200,tables[i])
            || !admit(next,sources[i],i==0 ? 11 : i==1 ? 10 : 10,strings[i])
            || !admit(next,0x17b18,0x18,"49928151ba16d4d778fc25da6e56f22e55368e6631644cf00b2d2b34edacfd2a")
            || !admit(next,0x17968,0xec,"28432a945418f5a53975c8489df08da118c1cfff2f2cf5c89f7fdd4734750ccc")
            || !admit(next,0x17a68,0x44,"c4099f38e050b5af569f08c442f41f92449935d00a940ac4ba36fca8b3c25dc6")
            || !admit(next,0x17df2,0x18,"87f6568d4270e56cd6fd1e9487d5cd80fd10dfadd5dca5164575f2874133dfe9")
            || !admit(next,0x17e22,0x70,"a37600c292bcbbb7e48337613517f413c72790c78e9c181950e6f85ec91c2486")
            || static_cast<std::uint32_t>(0x144cc+static_cast<std::int16_t>(next.word(0x144cc+0x4d*2)))!=sources[i])
            return std::nullopt;
        const auto name_index=next.bytes_[0x117c3];
        const auto name=std::int64_t(0x2bae4)+static_cast<std::int16_t>(next.word(0x2bae4+name_index*2));
        if (name<0x2bae4 || name>=0x2c046) return std::nullopt;
        AtariProductionTextReceipt receipt{{},labels[i],sources[i],232,164,i==0 ? 80U : 64U,8};
        const auto glyph=[&](std::uint8_t ch) {
            const auto g=AtariStartupTextGlyphProjection::project(next.bytes_,next.owned_,ch);
            if (!g) return false;
            for(const auto& w:g->writes) {
                next.store(w.address,std::span(&w.value,1)); receipt.writes.push_back(w);
            }
            next.longword(0x178dc,g->next_cursor);
            return true;
        };
        unsigned alphabet=0;
        bool upper=true,ended=false;
        for(unsigned n=0;n<32;++n) {
            const auto at=static_cast<unsigned>(name)+n/2;
            if (at>=0x2c046) return std::nullopt;
            const auto byte=next.bytes_[at];
            const unsigned nibble=n&1U ? byte&15U : byte>>4U;
            if (!nibble) { ended=true; break; }
            if (nibble==1) { alphabet^=1U; continue; }
            auto ch=next.bytes_[0x17e94+alphabet*16+nibble];
            if (upper && ch!=0x20) ch=static_cast<std::uint8_t>(ch-0x20);
            upper=ch==0x20;
            if (!glyph(ch)) return std::nullopt;
        }
        if (!ended) return std::nullopt;
        next.word_at(0x17a54,0x1d29);
        next.longword(0x178dc,0x71100+41*640+14*8+1);
        const auto label=AtariStartupTextCommandProjection::string(next.bytes_,next.owned_,0x4d,next.selection_);
        if (!label) return std::nullopt;
        for(const auto& w:label->writes) {
            next.store(w.address,std::span(&w.value,1)); receipt.writes.push_back(w);
        }
        next.longword(0x178dc,label->cursor); next.longword(0x178e0,label->line_start);
        next.longword(0x178d4,label->foreground); next.longword(0x178d8,label->background);
        next.word_at(0x17a54,0x1e2b);
        next.longword(0x178dc,0x71100+43*640+15*8);
        // $17e30 prints the selected team's byte-sized strength in three
        // columns, suppressing leading zeroes.
        unsigned strength=next.bytes_[0x117c4];
        if (strength>99) return std::nullopt;
        if (!glyph(' ')) return std::nullopt;
        if (!glyph(strength>=10 ? static_cast<std::uint8_t>('0'+strength/10) : ' ')
            || !glyph(static_cast<std::uint8_t>('0'+strength%10))) return std::nullopt;
        const std::array<std::uint8_t,1> no_pad{0};
        next.store(0x17e0a,no_pad); next.store(0x178f4,no_pad);
        ram=std::move(next);
        return receipt;
    }

    [[nodiscard]] static std::optional<AtariProductionTextReceipt> project_default_label(
        AtariReloadRam& ram) {
        if (ram.callback_pending_ || ram.selection_<1 || ram.selection_>3
            || !ram.read(0x11d1e,4) || ram.long_at(0x11d1e)!=0x11dc6
            || !supported_record(ram)
            || !ram.read(0x178dc,4) || ram.long_at(0x178dc)!=0x772f9
            || !ram.read(0x178d4,8) || ram.long_at(0x178d4)!=0x178cc
            || ram.long_at(0x178d8)!=0x17854) return std::nullopt;
        auto next=ram;
        constexpr const char* tables[]={
            "962294ca51a4cc1f51de1d20d2e930e7794d47e557cf6be95dc0f3c5795b7e11",
            "d66c348107e517e70ad71df7800e8e2437acf536410a0829c6636a9ed9390555",
            "579b9e1ea34e64fdfe9d0859d812718a7fef411a8e49b0b48c4d6d1dfa869c44"};
        constexpr std::uint32_t sources[]={0x14af5,0x14b3d,0x14b37};
        constexpr const char* strings[]={
            "559e443c79aaffcfa4fdc6bf3623dd5eb69ab0153896533511de9638e3dee985",
            "1923d07a55c3b51386b28eb992b6ea36ac255ef92c6cadf21754ca0ab7c4f6a7",
            "b3e03e4d213aa524b60f8e06e58afbc8b8fde8f04e9e1b56eaac845824f8fa43"};
        constexpr const char* labels[]={
            "deuteros.atari.production.none-en","deuteros.atari.production.none-fr",
            "deuteros.atari.production.none-de"};
        const auto i=next.selection_-1;
        if (!admit(next,0x1cef0,0x64,"da743439b1bfcc3113bb99df408f73c809f38af2763d4222ec5da953ccd017b6")
            || !admit(next,0x17b18,0x18,"49928151ba16d4d778fc25da6e56f22e55368e6631644cf00b2d2b34edacfd2a")
            || !admit(next,0x17968,0xec,"28432a945418f5a53975c8489df08da118c1cfff2f2cf5c89f7fdd4734750ccc")
            || !admit(next,0x17a68,0x44,"c4099f38e050b5af569f08c442f41f92449935d00a940ac4ba36fca8b3c25dc6")
            || !admit(next,0x17df2,0x18,"87f6568d4270e56cd6fd1e9487d5cd80fd10dfadd5dca5164575f2874133dfe9")
            || !admit(next,0x17b64,0x46,"fc2b20d987358c2a4fde84835327aea241bc2785e22704241cec31f6c99b25d9")
            || !admit(next,0x17ba0,0x92,"ce7b8130094465d86ac10f22355218b4d178434a71b77390b4ad9b3ab8bfc590")
            || !admit(next,0x173d6,0x300,"97c9f0ceaa5f01ee3fe922f3ab3e628b791600f1338f9da8e1d45fb99b8d6297")
            || !admit(next,0x17854,0x80,"b1b2d86ced14101641fe6e59b422bb7ac4ba44306a15c9e33b4397334dd349ee")
            || !admit(next,0x144cc,0x200,tables[i])
            || !admit(next,sources[i],i==0 ? 9 : 6,strings[i])
            || static_cast<std::uint32_t>(0x144cc+static_cast<std::int16_t>(next.word(0x144cc+0x4a*2)))!=sources[i])
            return std::nullopt;
        auto label=AtariStartupTextCommandProjection::string(next.bytes_,next.owned_,0x4a,next.selection_);
        if (!label) return std::nullopt;
        for(const auto& w:label->writes) next.store(w.address,std::span(&w.value,1));
        next.longword(0x178dc,label->cursor); next.longword(0x178e0,label->line_start);
        next.longword(0x178d4,label->foreground); next.longword(0x178d8,label->background);
        const std::array<std::uint8_t,1> direct{0}; next.store(0x178f4,direct);
        AtariProductionTextReceipt receipt{std::move(label->writes),labels[i],sources[i],248,156,
            i==0 ? 64U : 40U,8};
        ram=std::move(next);
        return receipt;
    }

    // $1d268 resumes after $1cdb4. On the observed empty record,
    // $1d20a selects mode $d and dispatches sound $d before installing
    // the foreground handler. Only this sound-table case is owned.
    [[nodiscard]] static bool project_default_return(AtariReloadRam& ram) {
        if (ram.callback_pending_ || !ram.read(0x11d1e,4) || ram.long_at(0x11d1e)!=0x11dc6
            || !supported_record(ram)
            || !ram.read(0x1d208,2) || (ram.word(0x1d208)!=0 && ram.word(0x1d208)!=13 && ram.word(0x1d208)!=6)
            || !ram.read(0x29f12,4) || ram.long_at(0x29f12)!=0x2a866
            || !ram.read(0x298a6,1) || ram.bytes_[0x298a6]
            || !ram.read(0x29f94,1) || ram.bytes_[0x29f94]
            || !ram.read(0x298a8,2)) return false;
        auto next=ram;
        if (next.word(0x1d208)==13 || next.word(0x1d208)==6) {
            if (!admit(next,0x1d268,0x32,"65e9ee1d7299a8ad1c7ea17b70c1d862b2449cf36ed7770078d926a5fce9004f")
                || !admit(next,0x1d20a,0x50,"499be20871d0ea635e66f9dc0af7356e4bd556a984db303295b3926161419dde"))
                return false;
            const std::array<std::uint8_t,1> active{1};
            next.store(0x13e86,active);
            next.word_at(0x1aea6,4); next.word_at(0x18894,next.word(0x1d208)==6 ? 2 : 0);
            next.longword(0x1a416,0x197c0);
            ram=std::move(next);
            return true;
        }
        if (!admit(next,0x1d268,0x32,"65e9ee1d7299a8ad1c7ea17b70c1d862b2449cf36ed7770078d926a5fce9004f")
            || !admit(next,0x1d20a,0x50,"499be20871d0ea635e66f9dc0af7356e4bd556a984db303295b3926161419dde")
            || !admit(next,0x1d726,0x20,"b40c6d8b6ac5635e54627ac99ef63cda1b37df77340163d5552c0c4ad9bb7f26")
            || !admit(next,0x18b68,1,"6e340b9cffb37a989ca544e6bb780a2c78901d3fb33738768511a30617afa01d")
            || !admit(next,0x29fe2,0x194,"173d8abf63354a5be8d0a0b4f00dc18f22acf5a2b25196d0e34d7e693fdb3740")
            || !admit(next,0x2a936,16,"0b9019436ed3e7b1df51bfcea375f079a1ac85adb13bb540c1dbb7ec63d91e5e")
            || !admit(next,0x2a7ea,4,"abd199458a01f7bbaabf0fb9c2f06afdd2fa0e6209d146058bb9086d12b33f06")
            || !admit(next,0x2b862,18,"e3133baa047b254dc43e7514c4513be72d934bac4f028fe45b4a0ae7546e7d96")
            || !admit(next,0x2ae4e,34,"1d9fac1c006876148f51d41da51951f3ff84d7a8a62af2d5dcf0f0f90c9480ae")
            || !admit(next,0x2ae70,130,"3110ef9de0f009fb9332490f08968821d75987493bf68991e13e70213cc00b32")
            || !admit(next,0x2ad16,34,"e70bbfc2ae64874d59d635fa7ec9c06bf899af91f7b887a2550b89a0da7bfb81")
            || next.long_at(0x2a7ea)!=0xffc || next.word(0x2a936)!=1
            || next.word(0x2a938)!=0xf0 || next.word(0x2a93a)!=0x5e8
            || next.word(0x2a93c)!=0x60a || next.word(0x2a93e)!=0x4b0
            || next.word(0x2a940)!=0x4b0 || next.word(0x2a942)!=0xffff
            || next.word(0x2a944)!=0xffff) return false;
        const std::array<std::uint8_t,1> active{1}, zero{0};
        next.store(0x13e86,active);
        next.word_at(0x1aea6,4); next.word_at(0x18894,0); next.word_at(0x1d208,13);
        next.store(0x18b69,zero);
        next.store(0x29c92,std::span(next.bytes_).subspan(0x2b864,16));
        next.longword(0x298ca,0x29c92);
        constexpr std::uint32_t sources[]={0x2ae4e,0x2ae70,0x2ad16,0x2ad16};
        constexpr unsigned sizes[]={32,128,32,32};
        for(unsigned ch=0;ch<4;++ch) {
            const auto dest=0x298d2U+ch*0xa0U;
            next.store(dest,std::span(next.bytes_).subspan(sources[ch]+2,sizes[ch]));
            next.longword(0x298b2U+ch*4,dest);
        }
        next.word_at(0x298a8,0xf0);
        next.longword(0x1a416,0x197c0);
        ram=std::move(next);
        return true;
    }

    // The dispatched handler returns to $1a54c. The subsequent status
    // check finds the same Earth status and reaches the mouse wait.
    [[nodiscard]] static bool project_default_resume(AtariReloadRam& ram) {
        if (ram.callback_pending_ || !ram.read(0x13e86,1) || ram.bytes_[0x13e86]!=1
            || !ram.read(0x13e88,4) || ram.long_at(0x13e88)!=0x80000000
            || !ram.read(0x13e8c,4) || ram.long_at(0x13e8c)!=0xf1
            || !ram.read(0x11d48,1) || ram.bytes_[0x11d48]
            || !ram.read(0x11d1a,1) || ram.bytes_[0x11d1a]
            || !ram.read(0x1d208,2) || (ram.word(0x1d208)!=13 && ram.word(0x1d208)!=6)) return false;
        auto next=ram;
        if (!admit(next,0x1a54c,6,"a8f22b17516fa59ee449873a875013f4589fff10809d11cfc2ab5a883ed60432")
            || !admit(next,0x18bfc,0xe4,"e12aca96891e0b38379be5d61b52d272b081e6e53f0d6c8e024fc3e4e6575df1"))
            return false;
        ram=std::move(next);
        return true;
    }

    [[nodiscard]] static bool wait_input(AtariReloadRam& ram,bool left,bool right) {
        if (ram.callback_pending_ || !ram.read(0x17fce,2) || ram.word(0x17fce)>3)
            return false;
        ram.word_at(0x17fce,(left ? 1U : 0U)|(right ? 2U : 0U));
        return true;
    }

    // $16e78 returns only after both buttons are up. The tail at
    // $1858e draws the cursor and clears the right-button latch.
    [[nodiscard]] static bool project_wait_release(AtariReloadRam& ram) {
        if (ram.callback_pending_ || !ram.read(0x17fce,2) || ram.word(0x17fce)
            || !ram.read(0x17fd3,2) || ram.bytes_[0x17fd3] || ram.bytes_[0x17fd4]!=1
            || !ram.read(0x17fd6,4) || ram.long_at(0x17fd6)!=0x18502
            || !ram.read(0x17fc2,2) || !ram.read(0x17fc8,2)) return false;
        auto next=ram;
        if (!admit(next,0x16e78,0xe,"e1fa9f96332437bf74f76f9d28bb740a5509b4f7e44dc6210c181c15c4ba4344")
            || !admit(next,0x1a552,0xc,"8fc969c1911b9b2e8d15975c1e81cd25fc0757e1f78b29f52b4c93e0863787c9")
            || !admit(next,0x1858e,0xe,"afc28748bf30ec0867b340bff9191f961f35c8fa2b4cb1268c787af552144e94")
            || !admit(next,0x185a6,0x34,"4e3e5fc4a2474589605d33242e05f27fa469aad793c7c09204a49228c4ad4b2c"))
            return false;
        const auto x=next.word(0x17fc2),y=next.word(0x17fc8);
        AtariStartupCursorState cursor{x,y,0x18502,0,1};
        if (!AtariStartupCursorProjection::project(next,cursor)) return false;
        const std::array<std::uint8_t,2> flags{cursor.drawn,0};
        next.store(0x17fd3,flags);
        next.startup_foreground_services_projected_=false;
        next.startup_foreground_idle_poll_projected_=false;
        ram=std::move(next);
        return true;
    }

    // The return from $1858e reaches $17230. With no pending animation,
    // the source updates the X movement timer and resumes the foreground.
    [[nodiscard]] static bool project_after_wait(AtariReloadRam& ram) {
        if (ram.callback_pending_ || !ram.read(0x17fd3,2)
            || ram.bytes_[0x17fd3]!=1 || ram.bytes_[0x17fd4]
            || !ram.read(0x17fc2,2) || !ram.read(0x170fa,2)) return false;
        auto next=ram;
        if (!admit(next,0x17230,0x2a,"c2a1b5afba04cb8547e61d5cab2eaf4b4eddeea91066a030fe3b3019a1bbb6c8")
            || !admit(next,0x1bfc0,0x10,"ced5157946c51607c1b1c0999ee0b064d760398dd5ae57622a2619cf61e09c71")
            || !admit(next,0x1ad26,0x14,"e7a73f7b446927b8a0e57a6411bf203f60177764380d68719f046aa109bc1be1"))
            return false;
        constexpr const char* zero="6e340b9cffb37a989ca544e6bb780a2c78901d3fb33738768511a30617afa01d";
        if ((!next.read(0x1885d,1) && !admit(next,0x1885d,1,zero))
            || next.bytes_[0x1885d]) return false;
        // The VBL seconds service can set the pending refresh flag while
        // the mouse wait is active. Only the empty-table branch is owned.
        if (!next.read(0x1885c,1)) {
            if (next.bytes_[0x1885c]==0) {
                if (!admit(next,0x1885c,1,zero)) return false;
            } else if (next.bytes_[0x1885c]==1) {
                if (!admit(next,0x1885c,1,"4bf5122f344554c53bde2ebb8cd2b7e3d1600ad631c385a5d7cce23c7785459a")) return false;
            } else return false;
        }
        if (next.bytes_[0x1885c]) {
            if (next.bytes_[0x1885c]!=1 || !next.read(0xb7f6,1)
                || next.bytes_[0xb7f6]==2 || !next.read(0x1aea6,2)
                || next.word(0x1aea6)!=4
                || !admit(next,0x1bfd2,0x84,"49a402e4bf5f72f0798c1c85e0ec5e3780c597d0912342411aadddcab6e96575")
                || !admit(next,0x13e90,160,"b393978842a0fa3d3e1470196f098f473f9678e72463cb65ec4ab5581856c2e4")
                || !admit(next,0x1c056,0x12,"dbf53adb41a1686497b8d5214536499eeb6df414733faf84942ca6e92e97d9be"))
                return false;
            const std::array<std::uint8_t,1> clear{0};
            next.store(0x1885c,clear);
            next.store(0x1bfd0,clear);
        }
        if (next.word(0x170fa)!=next.word(0x17fc2)) {
            next.word_at(0x170fa,next.word(0x17fc2)); next.longword(0x170f6,0);
        } else if (!next.read(0x170f6,4) || next.long_at(0x170f6)>=60000) return false;
        ram=std::move(next);
        return true;
    }

    // The XBIOS 6 request made during Production is delivered by VBL.
    [[nodiscard]] static std::optional<std::array<std::uint16_t,16>> display_palette(
        const AtariReloadRam& ram) {
        if (!ram.read(0x18884,1) || (*ram.read(0x18884,1))[0]!=1) return std::nullopt;
        const auto bytes=ram.read(0x1447a,32);
        if (!bytes) return std::nullopt;
        std::array<std::uint16_t,16> palette{};
        for(unsigned i=0;i<16;++i) {
            palette[i]=static_cast<std::uint16_t>(((*bytes)[i*2]<<8U)|(*bytes)[i*2+1]);
            if (palette[i]&0xf888U) return std::nullopt;
        }
        return palette;
    }

    // The following resources still have intervening source services.
    [[nodiscard]] static bool project_remaining_resources(AtariReloadRam& ram) {
        auto next=ram;
        if (!project_next_resource(next)
            || !resource<1104>(next,{0x2c568,"8c71574e1ef92a0931ac4c1408798db6cb3d5d3bc36e157e7331e2ac9f2ef1df",
                0x2d0aa,"d385d68b3fa7080f706f10a0fedd5cc04f03740cfc3ea76c38e795a7eb1c6ecf",
                0x5772e,743,"7196d081d404ecc75c09aaf1637325f62f4f8ecdfd9d7bb10f28870c6b8ba315",
                12,46,0,0,0x69400,224,true})
            || !prepare_default_descriptor(next)
            || !resource<1536>(next,{0x2c5d8,"1d646573b84bd14ddf9565cf086c5c6f715f1f9e98db79abb564831c6ea1c540",
                0x2d13e,"e12e2788145e23f562d22f97696ec488ff622528811245fa7ebc5d79d2dfdb76",
                0x5adda,1074,"fa45eac94f96957d5d05dede448561adbf6cba617867fb59d1f503a31ca73a23",
                16,48,4,44,0,160,true}))
            return false;
        ram=std::move(next);
        return true;
    }

    [[nodiscard]] static std::optional<AtariProductionGraphicsPrefixReceipt> project_prefix(
        AtariReloadRam& ram) {
        if (ram.callback_pending_ || !ram.read(0x11d1e,4) || ram.long_at(0x11d1e)!=0x11dc6
            || !ram.read(0x16e40,4) || ram.long_at(0x16e40)!=0x71100)
            return std::nullopt;
        auto next=ram;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if (a>next.bytes_.size() || n>next.bytes_.size()-a
                || to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        if (!admit(0x1cdb4,0x1e,"a84757a39e9c2920fd37f90a7fb9470a8b9111b91877ab8811b738c4052d451b")
            || !admit(0x2cb88,0x36c,"10aa2dcbaaa33c9c8bdc1a6cfe996c55cc96822edb8f82147c0babd9e0993ba9")
            || !admit(0x2c3a8,14,"f5896e7b94562dbfad6316c233230acae6e337fab1c6385709f123ee9f03eeda")
            || !admit(0x2c3b6,14,"bab5832f6496c4f1518ba2a2d2c003b3201683ae25c4bec64c0d1d86455950d4")
            || !admit(0x2cfd2,4,"1ea701a0af0901a818e95398d7e4dfed22f3331692657cde1bc67e9ef93c9144")
            || !admit(0x2cfca,4,"8e32769e2218f40428680ac911b277ea504e6490479d62cdc314f619d547f8e0")
            || !admit(0x407d8,6883,"dcc8892bc82df134c630258c7bfc10e9ca61482165bfc7f9602860dee2b44e35")
            || !admit(0x3ded4,2377,"54a83198e9c88198e5de370da34a753cea39fb74fc8ba1a21056014ddb33ffd6"))
            return std::nullopt;
        if (next.word(0x2c3a8)!=0x17 || next.word(0x2c3aa)!=3 || next.word(0x2c3ac)!=16
            || next.long_at(0x2c3ae) || next.word(0x2c3b2)!=0x1f3e || next.word(0x2c3b4)!=160
            || next.word(0x2c3b6)!=0x15 || next.word(0x2c3b8)!=17 || next.word(0x2c3ba)!=16
            || next.long_at(0x2c3bc) || next.word(0x2c3c0)!=0x1f3e || next.word(0x2c3c2)!=160
            || 0x2d2c6U+next.long_at(0x2cfd2)!=0x407d8
            || 0x2d2c6U+next.long_at(0x2cfca)!=0x3ded4
            || next.word(0x407d8)!=64 || next.word(0x407da)!=168
            || next.word(0x3ded4)!=12 || next.word(0x3ded6)!=0x8085)
            return std::nullopt;
        const auto first=AtariStartupPlanarRle::decode<21504>(*next.read(0x407d8,6883));
        const auto second=AtariStartupPlanarRle::decode<3192>(*next.read(0x3ded4,2377));
        if (!first || !second) return std::nullopt;
        // The first stream writes interleaved rows. The second uses the
        // planar branch of $2cc08 and interleaves its four planes.
        constexpr std::uint32_t screen=0x71100;
        for (unsigned row=0;row<168;++row)
            next.store(screen+16*160+3*8+row*160,std::span(*first).subspan(row*128,128));
        for (unsigned plane=0;plane<4;++plane)
            for (unsigned row=0;row<133;++row)
                for (unsigned col=0;col<3;++col) {
                    const auto i=((plane*133+row)*3+col)*2;
                    next.store(screen+16*160+17*8+plane*2+row*160+col*8,
                        std::span(*second).subspan(i,2));
                }
        next.word_at(0x2c046,12); next.word_at(0x2c048,0x8085);
        next.word_at(0x2c04a,3); next.word_at(0x2c04c,133);
        ram=std::move(next);
        return AtariProductionGraphicsPrefixReceipt{0x1cdd2,21504+3192};
    }

private:
    // The first completed Production team occupies the selected record.
    // Bytes 2 and 3 still select the same default panel as the empty record.
    [[nodiscard]] static bool supported_record(const AtariReloadRam& ram) {
        return ram.read(0x11dc6,2) && ram.read(0x11dc8,2) && ram.word(0x11dc6)<=1
            && (ram.word(0x11dc8)==0 || (((ram.word(0x11dc6)==1
                    && ram.bytes_[0x11dc8]>=1 && ram.bytes_[0x11dc8]<=3 && ram.bytes_[0x11dc9]==2)
                || (ram.word(0x11dc6)==0 && ram.bytes_[0x11dc8]>=1
                    && ram.bytes_[0x11dc8]<=3 && ram.bytes_[0x11dc9]==0))
                && ram.read(0x11dca,2) && ram.bytes_[0x11dca]==0x40));
    }

    // $1cebc rewrites descriptor $44 on the empty-record branch.
    // Other record values require their own source selection.
    [[nodiscard]] static bool prepare_default_descriptor(AtariReloadRam& ram) {
        if ((!ram.read(0x11dc6,2) && !admit(ram,0x11dc6,4,
                "df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119"))
            || (!ram.read(0x11dc8,2) && !admit(ram,0x11dc8,2,
                "96a296d224f285c67bee93c30f8a309157f0daa35dc5b87e410b78630a09cfc7"))
            || !supported_record(ram)
            || (!admit(ram,0x2c5d8,14,"8080e75c08f7f1089e7d39bcc385c9defda9395527c980047d8b0252e78d15b7")
                && !admit(ram,0x2c5d8,14,"1d646573b84bd14ddf9565cf086c5c6f715f1f9e98db79abb564831c6ea1c540")))
            return false;
        ram.word_at(0x2c5d8,0x72);
        ram.longword(0x2c5da,0x0004002c);
        return true;
    }

    struct Resource {
        std::uint32_t descriptor;
        const char* descriptor_hash;
        std::uint32_t pointer;
        const char* pointer_hash;
        std::uint32_t source;
        std::size_t encoded_size;
        const char* encoded_hash;
        unsigned width,rows,x,y;
        std::uint32_t base;
        unsigned stride;
        bool planar;
    };

    [[nodiscard]] static bool admit(AtariReloadRam& ram,std::uint32_t a,std::size_t n,
        const char* hash) {
        if (a>ram.bytes_.size() || n>ram.bytes_.size()-a
            || to_hex(sha256(std::span(ram.bytes_).subspan(a,n)))!=hash) return false;
        std::fill_n(ram.owned_.begin()+a,n,1);
        return true;
    }

    template<std::size_t Size>
    [[nodiscard]] static bool resource(AtariReloadRam& ram,const Resource& r) {
        if (!admit(ram,r.descriptor,14,r.descriptor_hash)
            || !admit(ram,r.pointer,4,r.pointer_hash)
            || !admit(ram,r.source,r.encoded_size,r.encoded_hash)
            || 0x2d2c6U+ram.long_at(r.pointer)!=r.source
            || ram.word(r.descriptor+2)!=r.x || ram.word(r.descriptor+4)!=r.y
            || ram.long_at(r.descriptor+6)!=r.base || ram.word(r.descriptor+12)!=r.stride
            || ram.word(r.source)!=r.width
            || ram.word(r.source+2)!=(r.rows|(r.planar ? 0x8000U : 0U))
            || r.width>UINT16_MAX || r.rows>0x7fffU
            || Size!=static_cast<std::size_t>(r.width)*r.rows*2U || (r.planar && r.width%4)) return false;
        const auto decoded=AtariStartupPlanarRle::decode<Size>(*ram.read(r.source,r.encoded_size));
        if (!decoded) return false;
        const auto base=(r.base ? r.base : 0x71100U)+r.y*r.stride+r.x*8U;
        if (base>=ram.bytes_.size() || (r.rows-1)*r.stride+r.width*2>ram.bytes_.size()-base)
            return false;
        ram.word_at(0x2c046,static_cast<std::uint16_t>(r.width));
        ram.word_at(0x2c048,static_cast<std::uint16_t>(r.rows|(r.planar ? 0x8000U : 0U)));
        if (!r.planar) {
            for (unsigned row=0;row<r.rows;++row)
                ram.store(base+row*r.stride,std::span(*decoded).subspan(row*r.width*2,r.width*2));
        } else {
            const auto groups=r.width/4;
            ram.word_at(0x2c04a,static_cast<std::uint16_t>(groups));
            ram.word_at(0x2c04c,static_cast<std::uint16_t>(r.rows));
            for (unsigned plane=0;plane<4;++plane)
                for (unsigned row=0;row<r.rows;++row)
                    for (unsigned col=0;col<groups;++col) {
                        const auto i=((plane*r.rows+row)*groups+col)*2;
                        ram.store(base+plane*2+row*r.stride+col*8,
                            std::span(*decoded).subspan(i,2));
                    }
        }
        return true;
    }
};

} // namespace eon
