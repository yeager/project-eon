#pragma once

#include "engine/deuteros_atari_startup_clock_seed.hpp"
#include "engine/deuteros_atari_startup_cursor.hpp"
#include "engine/deuteros_atari_startup_text_commands.hpp"
#include "engine/deuteros_atari_startup_map_continuation.hpp"
#include "engine/deuteros_atari_startup_post_resource_prefix.hpp"

namespace eon {

struct AtariStartupMapCursorReceipt {
    std::uint32_t stop_before_address;
    AtariStartupCursorReceipt cursor;
    std::uint32_t score;
};

struct AtariStartupForegroundLabel {
    const char* id;
    std::uint32_t source;
    unsigned x, y, width, height;
};

// $171f6..$17224 after the eight source map blocks. The initial
// cursor background is admitted only if its gathered bytes match the
// independently observed source screen. The text and input remain pending.
class AtariStartupMapToCursorProjection {
public:
    // The index-five stream starts with two adjacent, source-identified
    // credit labels. Their native cells are eight pixels wide and high.
    [[nodiscard]] static std::optional<std::array<AtariStartupForegroundLabel,2>>
    foreground_labels(const AtariReloadRam& ram) {
        if (!ram.startup_foreground_text_projected_ || ram.selection_<1 || ram.selection_>3)
            return std::nullopt;
        constexpr std::array<std::uint32_t,3> starts{0x14837,0x1483c,0x14836};
        constexpr std::array<unsigned,3> credit_lengths{16,19,19}, language_lengths{7,8,7};
        constexpr std::array<const char*,3> credits{
            "deuteros.atari.start.credit-en","deuteros.atari.start.credit-fr","deuteros.atari.start.credit-de"};
        constexpr std::array<const char*,3> languages{
            "deuteros.atari.start.credit-language-en","deuteros.atari.start.credit-language-fr",
            "deuteros.atari.start.credit-language-de"};
        const auto i=ram.selection_-1;
        const auto prefix=ram.read(starts[i],7);
        if (!prefix || (*prefix)[0]!=0x10 || (*prefix)[1]!=15 || (*prefix)[2]!=0x11
            || (*prefix)[3]!=0 || (*prefix)[4]!=0x16 || (*prefix)[5]!=0 || (*prefix)[6]!=1)
            return std::nullopt;
        const auto source=starts[i]+7U;
        if (!ram.read(source,credit_lengths[i]+language_lengths[i])) return std::nullopt;
        return std::array<AtariStartupForegroundLabel,2>{{
            {credits[i],source,0,4,credit_lengths[i]*8U,8},
            {languages[i],source+credit_lengths[i],credit_lengths[i]*8U,4,language_lengths[i]*8U,8}
        }};
    }

    // $17224 calls $17b18 with D0=5 after the comparison at $17208.
    // The following graphics and input services remain outside this receipt.
    [[nodiscard]] static std::optional<AtariStartupTextCommandReceipt> project_foreground_text(AtariReloadRam& ram) {
        const auto code=ram.read(0x17224,6);
        if (!ram.startup_cursor_projected_ || ram.startup_foreground_text_projected_
            || ram.callback_pending_ || !code
            || to_hex(sha256(*code))!="670af3e6b94a3bcfbb0358cce81529fecf3cef51cca202d721900dadeb073191")
            return std::nullopt;
        const auto text=AtariStartupTextCommandProjection::string(
            ram.bytes_,ram.owned_,5,ram.selection_);
        if (!text) return std::nullopt;
        auto next=ram;
        for (const auto& w:text->writes) {
            const std::array<std::uint8_t,1> value{w.value}; next.store(w.address,value);
        }
        next.longword(0x178dc,text->cursor); next.longword(0x178e0,text->line_start);
        next.longword(0x178d4,text->foreground); next.longword(0x178d8,text->background);
        next.startup_foreground_text_projected_=true;
        ram=std::move(next);
        return text;
    }

    // $1a680 selects the right sidebar using X+15 and 16-line rows.
    // Only the clear bits of the initial $b01e mask take the zero-action path.
    [[nodiscard]] static std::optional<unsigned> inactive_right_sidebar(unsigned x,unsigned y) {
        if (x>=82 || y<88 || y>191) return std::nullopt;
        const unsigned index=((y-88U)>>4U)*2U+(x+15U>=48U ? 1U : 0U);
        if (index>=14 || (0xbc1U & (1U<<index))) return std::nullopt;
        return index;
    }

    // Source branches with no action or text dispatch in the initial state.
    [[nodiscard]] static bool foreground_position_supported(unsigned x,unsigned y) {
        if (x>639 || y<7 || y>191) return false;
        if (inactive_right_sidebar(x,y)) return true;
        if (x<33 && y>=88 && y<104) return true;
        if (x<33 && y>=136 && y<168) return true;
        if (x>=415 && x<447 && y>=120 && y<136) return true;
        if (x>=383 && x<415 && y>=120 && y<136) return true;
        if (x>=511 && x<573 && y>=120 && y<136) return true;
        const unsigned destination=0x71100U+(y-7U)*160U+(((x>>1U)&0xfff0U)>>1U);
        if (destination+15U*160U+16U>0x78e00U) return false;
        // $1a680 requires an initialized sidebar table. The bottom strip
        // $1a71e dispatches text index 26. Both remain separate boundaries.
        if (x<82 && y>=79) return false;
        if (x<82 && y>=16) {
            const unsigned index=((y-16U)>>4U)*2U+(x+15U>=48U ? 1U : 0U);
            // The initial source word at $b008 is $0071. Its set bits
            // dispatch text/actions through $1a5da.
            if (index!=0 && (0x71U & (1U<<index))) return false;
        }
        if (x>=113 && x<=302 && y>=186) return false;
        return true;
    }

    [[nodiscard]] static bool project_foreground_left_state(AtariReloadRam& ram,bool left) {
        if (ram.callback_pending_) return false;
        auto next=ram;
        if (!next.read(0x17fce,2)) {
            if (to_hex(sha256(std::span(next.bytes_).subspan(0x17fce,2)))!=
                "96a296d224f285c67bee93c30f8a309157f0daa35dc5b87e410b78630a09cfc7") return false;
        } else if (next.word(0x17fce)>1) return false;
        next.word_at(0x17fce,left ? 1 : 0);
        ram=std::move(next);
        return true;
    }

    // First pass only. Cursor coordinates (320,96) take the outside
    // branch at $1a572. The null $1a416 pointer and unchanged $1a3f6
    // cause $1a664 to return. $1bfc0 then returns with no pending work.
    [[nodiscard]] static bool project_foreground_idle_services(AtariReloadRam& ram) {
        if (!ram.startup_foreground_text_projected_ || ram.startup_foreground_services_projected_
            || ram.callback_pending_ || !ram.read(0x17fc2,2) || !ram.read(0x17fc8,2)
            || !foreground_position_supported(ram.word(0x17fc2),ram.word(0x17fc8))
            || !ram.read(0x1a3f6,4) || (ram.long_at(0x1a3f6)!=0 && ram.long_at(0x1a3f6)!=26
                && ram.long_at(0x1a3f6)!=13 && ram.long_at(0x1a3f6)!=15
                && ram.long_at(0x1a3f6)!=44 && ram.long_at(0x1a3f6)!=43 && ram.long_at(0x1a3f6)!=173
                && ram.long_at(0x1a3f6)!=82 && ram.long_at(0x1a3f6)!=18)
            || !ram.read(0x1a422,1)) return false;
        auto next=ram;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if (a>next.bytes_.size() || n>next.bytes_.size()-a
                || to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        if (!admit(0x1a424,0xe,"b3c8e5d2a78d597d8947083e9cbe469a785bdec2ac36992e185fdf3327dc657a")
            || !admit(0x1a512,0x14,"13eda3930218d0fcc18cb1b12fbe011fb87687c80f5100c426dbe739d4bd12a1")
            || !admit(0x1a55e,0x20,"f28ebe79dc589f99b1b8cf50e84896a7ed9f5745ed4361de4499d8b74cd1fc93")
            || !admit(0x1a6f6,0x4a,"273c97855ebc3116e2df45f965e925890bfd48b12e6e97604f60d56644953589")
            || !admit(0x1a740,0x1e,"900faee3abc871f1e1771349ef9f2141679c31f6b86728266863556dc2f278e1")
            || !admit(0x1a664,0xe,"a5e53ac3d22385c0cc25d4b90907d51d6e5c5b8b84f42f41a767d68f06414ecd")
            || ((!next.read(0x1a416,4)
                    && !admit(0x1a416,4,"df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119"))
                || (next.long_at(0x1a416)!=0
                    && !(next.long_at(0x1a416)==0x197c0 && next.read(0x1d208,2)
                        && (next.word(0x1d208)==13 || next.word(0x1d208)==6))
                    && next.long_at(0x1a416)!=0x1971a))
            || !next.read(0x2a49a,2)
            || !admit(0x1bfc0,0x10,"ced5157946c51607c1b1c0999ee0b064d760398dd5ae57622a2619cf61e09c71")
            || !admit(0x1ad26,0x14,"e7a73f7b446927b8a0e57a6411bf203f60177764380d68719f046aa109bc1be1")
            || (!next.read(0x17fce,2)
                ? !admit(0x17fce,2,"96a296d224f285c67bee93c30f8a309157f0daa35dc5b87e410b78630a09cfc7")
                : next.word(0x17fce)>1)
            || (!next.read(0x1885d,1)
                && !admit(0x1885d,1,"6e340b9cffb37a989ca544e6bb780a2c78901d3fb33738768511a30617afa01d"))
            || next.bytes_[0x1885d]!=0)
            return false;
        const auto x=next.word(0x17fc2), y=next.word(0x17fc8);
        const std::array<std::uint8_t,1> clear{0};
        if (next.word(0x17fce)) {
            // The active sidebar invokes a separate game action on press.
            if (next.long_at(0x1a3f6)!=0) return false;
            if (!admit(0x1a430,0x3c,"792c3410ff824953b1bdcfd8a8cf99f382884d9d6d0f94d6903e9b7e83d23e9c")
                || !admit(0x1a46c,0x10,"b15b37f7dc636819cb358bd5e526918ea0c0122562443de8aa1b26933da924f8")
                || !admit(0x18b68,1,"6e340b9cffb37a989ca544e6bb780a2c78901d3fb33738768511a30617afa01d"))
                return false;
            next.word_at(0x1a41e,x+15U); next.word_at(0x1a420,y);
            if (x<82) {
                next.word_at(0x18894,0); next.longword(0x1a406,0);
            }
        }
        next.store(0x1a422,clear); next.store(0x18b69,clear);
        const bool production=x<33 && y>=88 && y<104;
        const bool training=x<33 && y>=136 && y<152;
        const bool teams=x<33 && y>=152 && y<168;
        const bool recruit=x>=415 && x<447 && y>=120 && y<136
            && next.read(0x1a416,4) && next.long_at(0x1a416)==0x1971a;
        const bool return_to_pool=x>=383 && x<415 && y>=120 && y<136
            && next.read(0x1a416,4) && next.long_at(0x1a416)==0x1971a;
        const bool research_minus=x>=511 && x<543 && y>=120 && y<136
            && next.read(0x1a416,4) && next.long_at(0x1a416)==0x1971a;
        const bool research_plus=x>=543 && x<573 && y>=120 && y<136
            && next.read(0x1a416,4) && next.long_at(0x1a416)==0x1971a;
        if (production || training) {
            // $1a680 follows two pointers to the right-panel availability mask.
            if (!admit(0x1a680,0x76,"688593a4d4ff7514e7107c1ae4d82f670f13d0d76c9097a6ce77519131f04d4c")
                || !admit(0x1a412,4,"f1c78ccc70a7fe1f35d77bc7c58186c3c04aec164b564c3c626b1f6f23b77581")
                || !admit(0x1967e,0x3c,"7293bb542eaaafc6214fc9756b91c177fc3bf712fb8f3688ecb97c570600ad3c")
                || !admit(0xb020,4,"e75407f9270a4a413b0f73b224e70c948491e62d809174047e697f5aa74c72fb")
                || !admit(0xb01e,2,"5e5c0068d905404b460383a94fd59017c4628df6432916ffcf3be3ada4be7f5d")
                || !admit(0x19662,0x1c,"4663b8959a0bc6828d5b907f2341f98cc779305068704d43a398ae0436af3562")
                || next.long_at(0x1a412)!=0x1967e || next.long_at(0x1967e)!=0xb020
                || next.long_at(0xb020)!=0xb01e
                || !(next.word(0xb01e)&(training ? 64U : 1U))
                || next.word(training ? 0x1966e : 0x19662)!=(training ? 10 : 13)) return false;
            next.word_at(0x2a498,1);
            next.word_at(0x1a404,training ? 6 : 0); next.word_at(0x1a402,training ? 15 : 9);
        } else if (recruit || return_to_pool || research_minus || research_plus) {
            if (!admit(0x1971a,0x56,"b7ed473eb7e95227099c0232bec2a4e1ab7fcf7707ecdfcc91757af6d80c1834")) return false;
            next.word_at(0x1a404,3);
            next.word_at(0x1a402,research_plus ? 28 : research_minus ? 27 : recruit ? 26 : 25);
        } else if (const auto index=inactive_right_sidebar(x,y)) {
            // Follow the owned pointer chain and check the actual mask.
            if (!admit(0x1a680,0x76,"688593a4d4ff7514e7107c1ae4d82f670f13d0d76c9097a6ce77519131f04d4c")
                || !admit(0x1a412,4,"f1c78ccc70a7fe1f35d77bc7c58186c3c04aec164b564c3c626b1f6f23b77581")
                || !admit(0x1967e,0x3c,"7293bb542eaaafc6214fc9756b91c177fc3bf712fb8f3688ecb97c570600ad3c")
                || !admit(0xb020,4,"e75407f9270a4a413b0f73b224e70c948491e62d809174047e697f5aa74c72fb")
                || !admit(0xb01e,2,"5e5c0068d905404b460383a94fd59017c4628df6432916ffcf3be3ada4be7f5d")
                || next.long_at(0x1a412)!=0x1967e || next.long_at(0x1967e)!=0xb020
                || next.long_at(0xb020)!=0xb01e || (next.word(0xb01e)&(1U<<*index))) return false;
            next.word_at(0x2a498,1);
            next.word_at(0x1a404,*index); next.word_at(0x1a402,0);
        } else if (x<82) {
            if (!admit(0x1a576,0x2c,"958fa568cf90b5c06ce992c99a4e1d08fffcffdf4fe19a69f9872f1d18b23545")
                || !admit(0x1a5a2,0x38,"ed77ca2d7845ca7a30198a6d39fe5e591876ec7710a48f5adc09c1111d5ba5bc")
                || !admit(0x1963c,6,"018b3160cfa4dfe3b5d17e0d75858bc6b29310b0218cec79d36c974377f59d77")
                || !next.read(0xb01a,4) || next.long_at(0xb01a)!=0xb008
                || !admit(0xb008,2,"0c85b39d1274655a177d66ec7ccffed81b45d06c4105d61207f36ff51c542499")) return false;
            next.word_at(0x2a498,4);
            if (y>=16) {
                const unsigned index=((y-16U)>>4U)*2U+(x+15U>=48U ? 1U : 0U);
                next.word_at(0x1a404,index);
                next.word_at(0x1a402,index==0 ? 1 : 0);
            }
        } else {
            // $1a746 copies the owned $2a49a word after $1a6fe.
            next.word_at(0x2a498,next.word(0x2a49a));
        }
        // The Production descriptor compares X+15 against $150..$17f
        // and Y against $a3..$b2. The first entry selects action 60.
        const bool send_team=x>=321 && x<=368 && y>=163 && y<=178
            && next.read(0x1a416,4) && next.long_at(0x1a416)==0x197c0;
        const bool mining_rig=x>=533 && x<=595 && y>=18 && y<=145
            && next.read(0x1a416,4) && next.long_at(0x1a416)==0x197c0;
        if (mining_rig) {
            if (!next.read(0x1d208,2) || (next.word(0x1d208)!=13 && next.word(0x1d208)!=6)
                || !admit(0x197c0,0x1a,"b3b67f49b3526dd29210529e27d953bcf4a24e2e1c48a6320be8cfc4798a1320")
                || !admit(0x1a740,0x4a,"4d5f36e70f9ddd331fd77c73b908754e13aaeda747ca366f8232852cb8ea96cc"))
                return false;
            next.word_at(0x1a404,0); next.word_at(0x1a402,35);
        }
        if (send_team) {
            if (!next.read(0x1d208,2) || (next.word(0x1d208)!=13 && next.word(0x1d208)!=6)
                || !admit(0x197c0,0x1a,"b3b67f49b3526dd29210529e27d953bcf4a24e2e1c48a6320be8cfc4798a1320")
                || !admit(0x1a740,0x4a,"4d5f36e70f9ddd331fd77c73b908754e13aaeda747ca366f8232852cb8ea96cc"))
                return false;
            next.word_at(0x1a404,0); next.word_at(0x1a402,60);
        }
        const bool active=x<33 && y>=16 && y<32;
        if (teams) { next.word_at(0x1a404,8); next.word_at(0x1a402,17); next.word_at(0x2a498,1); }
        const unsigned action=mining_rig ? 82U : send_team ? 173U : production ? 13U : training ? 15U : teams ? 18U
            : (recruit || research_plus) ? 44U : (return_to_pool || research_minus) ? 43U : active ? 26U : 0U;
        if (next.long_at(0x1a3f6)!=action) {
            if (!admit(0x1a5da,0x24,"67886ef599a38eb5751e939dd626b502050b33cf7f994e67aa4402003d472a0a"))
                return false;
            // $17b18 reads the selected language's index 1 and 26 streams.
            constexpr unsigned labels[]={0x1480d,0x1480d,0x1480d};
            constexpr unsigned advance[]={0x148f3,0x14922,0x1491c};
            constexpr const char* empty_hash[]={
                "fb1dc3427b3fc665573d2db6a6ed9dc0b4e0590089188275fabfd0f554d6d46b",
                "681f5680127f71cdd6e73c2975beccae09aa1fb2745e38dd755a3ce2946aec8b",
                "dd4f708a48d0aeb3dcecd7576b1591c087326e75bd1db63216c9de11fb68dcd9"};
            constexpr const char* label_hash[]={
                "7306c38cb2526b34086fef37ffde957e178ef8cb1aba81687b6ba250d968c3e2",
                "7ef1b100ab1b7d1d34fa5d3a5e15a7d3e507850f02c86edfa9df94993431812c",
                "2a0db80ad0551033c4260733087ce456a41ce5fd154d873b8efdb4b5071140ba"};
            constexpr const char* advance_hash[]={
                "193c880949cd97198ee4b7c58d9296f562de6b15e920ffcd41a5b93d19a13dd3",
                "1fbf699b1f83147e3f0f938908ccdc4c44a5df97f47e746a77ec89777939c7bd",
                "6c52feed62ebcd265df192e526e552d00387aae04f92b7cabdc96a554e88e859"};
            const auto lang=next.selection_-1;
            constexpr unsigned production_sources[]={0x14897,0x148b1,0x1489e};
            constexpr const char* production_hashes[]={
                "3126af41ec013c9a828df999894d29cfbd68046fe80a75bf996e599697749191",
                "53aad5ebbf88a304840c55ca3caaccc191b2ffcbe4cd8867e7f9d825ae0c10b0",
                "a3a0d2f9dc0e1fc8bf85e41f99d4b65d8c936147af160bb15e6f5eca403e7307"};
            constexpr unsigned send_sources[]={0x15108,0x151e1,0x151eb};
            constexpr unsigned mining_sources[]={0x14b63,0x14bac,0x14bac};
            constexpr const char* mining_hashes[]={
                "dbdc5e3c32fdd98a2a89e9b21348b3144795d00ece04cc27b875cefaaf123475",
                "f2aa668124ae33d88b849537442158f635c916ddd54179122a2bf4bf944e5811",
                "29a077d34a5706d8d12fd4633827afe07dfc871fa7c90da2c4ccf31f8bc5ccd6"};
            constexpr unsigned training_sources[]={0x1487c,0x14893,0x14880};
            constexpr unsigned teams_sources[]={0x148c6,0x148ec,0x148e4};
            constexpr const char* teams_hashes[]={
                "957d6ff47803eea4a20c7f850b425a70563845a2828914543de8a25630c0cb0a",
                "4eb3f1a582e635fad4b9b4ffa210fa6ce7edb01cb78e23c2994497d92612746f",
                "3fbb203b1c50ea64417ab8c0685876a81a11dd9d542b92c57635245cb1292b82"};
            constexpr unsigned recruit_sources[]={0x149df,0x14a24,0x14a1d};
            constexpr unsigned pool_sources[]={0x149d0,0x14a15,0x14a0d};
            constexpr const char* pool_hashes[]={
                "bab7996ddca5bd72a899b8f5dcff8b46891917a4e16d1926b0554c2472203921",
                "d870614b26ef1012f1279f4c541f8700222957184f6b5f472cafd6bbd470eb84",
                "b3dc49163ed3b7dad6633c66af1161b36f72e2e64aee48d35071e4ce711f8286"};
            constexpr const char* training_hashes[]={
                "ab200ba809c13e9e5ae4ea670ee24862780f4335c89e87b62d115e524c83d151",
                "1d7f662a70696b73e9e9da38b9f203b4926aa609496370befda23841085cff46",
                "9aecddc525a223f298c6316378f8e3fe2514211ec30c7b370d588a862dbe76bb"};
            constexpr const char* recruit_hashes[]={
                "b84e1baeeec997e477c2a3dbf4a0fc33b2229204c9f20f7ae8de00bf108d0d13",
                "fe84af96677153b6561ba9d09ca422200af677ae3f04c3b3dd92b2ee1e5779b4",
                "cee53d6689828b86a01fd88575e9a6cad7223d528b1beb02af4ce342604eb7cf"};
            constexpr const char* send_hashes[]={
                "4b7e963fcdf5bde333643ecb70525abed1ef3746d9b4bd8fc624105ecfabf88a",
                "91ee84e5a0faa7dbef9fa9c187aa66f9756f05653468b0b9b712237e394e51c4",
                "7003cf1849bfbc556cbf607c7d3d3e7512dd2c4a48c47e7254000e1b2ae9c10e"};
            if (next.selection_<1 || next.selection_>3
                || !admit(0x1480c,0x80,empty_hash[lang])
                || !admit(labels[lang],0x80,label_hash[lang])
                || !admit(advance[lang],0x80,advance_hash[lang])
                || (production && !admit(production_sources[lang],0x80,production_hashes[lang]))
                || (training && !admit(training_sources[lang],0x80,training_hashes[lang]))
                || (teams && !admit(teams_sources[lang],0x80,teams_hashes[lang]))
                || ((recruit || research_plus) && !admit(recruit_sources[lang],0x80,recruit_hashes[lang]))
                || ((return_to_pool || research_minus) && !admit(pool_sources[lang],0x80,pool_hashes[lang]))
                || (send_team && !admit(send_sources[lang],0x80,send_hashes[lang]))
                || (mining_rig && (!admit(mining_sources[lang],lang==0 ? 17 : lang==1 ? 29 : 18,mining_hashes[lang])
                    || (lang==2 && !admit(0x176de,8,"f5a132d21ff9dccb14b95da887671ed639505c638f17681964410b894ce4d85a"))
                    || (lang==0 && !admit(0x14875,7,"359b4263614ab63663936695cc29bbc97722c8f4aa2d23b651db3b78a2319092")))))
                return false;
            next.longword(0x1a3f6,action);
            if (!action) next.word_at(0x1a402,0);
            if (action && !project_sidebar_sound_42(next)) return false;
            for (const unsigned index:{1U,training ? 10U : action}) {
                const auto text=AtariStartupTextCommandProjection::string(
                    next.bytes_,next.owned_,static_cast<std::uint8_t>(index),next.selection_);
                if (!text) return false;
                for (const auto& w:text->writes) next.store(w.address,std::span(&w.value,1));
                next.longword(0x178dc,text->cursor); next.longword(0x178e0,text->line_start);
                next.longword(0x178d4,text->foreground); next.longword(0x178d8,text->background);
                next.store(0x178f4,clear);
            }
        }
        next.startup_foreground_services_projected_=true;
        ram=std::move(next);
        return true;
    }

    // $29fe2 with D0=$42 uses the negative header and two channel copies.
    // PSG synthesis remains a separate service.
    [[nodiscard]] static bool project_sidebar_sound_42(AtariReloadRam& ram) {
        if (!ram.read(0x298a6,1) || ram.bytes_[0x298a6] || !ram.read(0x298a8,2)
            || !ram.read(0x29f12,4) || ram.long_at(0x29f12)!=0x2a866
            || !ram.read(0x29f94,1) || ram.bytes_[0x29f94]) return false;
        auto next=ram;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if (a>next.bytes_.size() || n>next.bytes_.size()-a
                || to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        if (!admit(0x29fe2,0x194,"173d8abf63354a5be8d0a0b4f00dc18f22acf5a2b25196d0e34d7e693fdb3740")
            || !admit(0x2ac86,16,"e0a52d14752f52d2407235a2344a183574d23c81a037300c26da8cdc56ae7bbe")
            || !admit(0x2b7aa,36,"d6fc1ad25603e7fc3a930f7892e7a61a73fdade1111c5625cee623222b815b62")
            || !admit(0x2b7cc,36,"34d058384ac9352fde8bf62bfd211a34e1ee38a69c8d863e08a16955c0775c6c"))
            return false;
        next.word_at(0x298a8,static_cast<std::uint16_t>(next.word(0x298a8)&0xfbU));
        for (unsigned ch=4;ch<6;++ch) {
            const unsigned source=ch==4 ? 0x2b7aa : 0x2b7cc;
            const unsigned destination=0x298d2U+ch*0xa0U;
            next.longword(0x298b2U+ch*4U,0);
            next.store(destination,std::span(next.bytes_).subspan(source+2,34));
            next.longword(0x298b2U+ch*4U,destination);
        }
        ram=std::move(next);
        return true;
    }

    // One foreground iteration with no pending console key. The source
    // selects GEMDOS direct console I/O ($187a2), whose no-key result is
    // zero. The caller must establish that no host key is pending.
    [[nodiscard]] static bool project_foreground_idle_poll(AtariReloadRam& ram, bool no_key_pending) {
        if (!no_key_pending || !ram.startup_foreground_services_projected_
            || ram.startup_foreground_idle_poll_projected_ || ram.callback_pending_
            || !ram.read(0x17fc2,2) || !ram.read(0x17fc8,2)
            || !foreground_position_supported(ram.word(0x17fc2),ram.word(0x17fc8))
            || !ram.read(0x13f36,1) || ram.bytes_[0x13f36]!=0) return false;
        auto next=ram;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if (a>next.bytes_.size() || n>next.bytes_.size()-a
                || to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        if (!admit(0x17236,0x1e,"05d552652ba5ad6ca74f72c4df6893aa9392ba26bd9a255e94b315ce3f26d3da") || !admit(0x17254,8,"a8d31be05585045a0f255f2e4ea57b9149af06a489c2a93418d5bf8a3d58c847")
            || !admit(0x1727c,0xa,"d3bda61ef1063ba2325c3de377585a490506b01b865d254a81cb9d9abdc17d18") || !admit(0x172d0,0x10,"be64dcd36d0517fbe5b9c5f5b813576762347086ea9fe2293c16487737fad3ce")
            || !admit(0x172fe,4,"ab007f83a4ed9c48cd9cef99d2816acd116fc92faefda3979104dae93f5df158") || !admit(0x1879a,0x14,"3cf9c20e2290eb9368afd0ab784dd2d47945cdc5bd62e63c07c78120a98cd372")
            || (!next.read(0x170fa,2) && !admit(0x170fa,2,"96a296d224f285c67bee93c30f8a309157f0daa35dc5b87e410b78630a09cfc7")) || !admit(0x17fbc,1,"6e340b9cffb37a989ca544e6bb780a2c78901d3fb33738768511a30617afa01d"))
            return false;
        // $17236 compares X with $170fa. A change clears the timer.
        if (next.word(0x170fa)==next.word(0x17fc2) && !next.read(0x170f6,4)
            && !admit(0x170f6,4,"df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119"))
            return false;
        if (next.word(0x170fa)!=next.word(0x17fc2)) {
            next.word_at(0x170fa,next.word(0x17fc2));
            next.longword(0x170f6,0);
        }
        // $17282 skips animation for a zero flag. $1879a takes the
        // direct console path and returns zero for the supplied no-key
        // state, so $172da branches back to $1722a.
        next.startup_foreground_idle_poll_projected_=true;
        ram=std::move(next);
        return true;
    }

    // Only the clock contribution of the installed $18898 VBL callback.
    // The full interrupt and subsequent palette timeout remain separate.
    [[nodiscard]] static bool project_foreground_clock_tick(AtariReloadRam& ram) {
        if (!ram.startup_foreground_idle_poll_projected_ || ram.callback_pending_
            || !ram.read(ram.queue_,32) || !ram.read(0x170f6,4)
            || ram.long_at(0x170f6)>=59996) return false;
        unsigned callbacks=0;
        for (unsigned i=0;i<8;++i) callbacks+=ram.long_at(ram.queue_+4*i)==0x18898;
        if (callbacks!=1) return false;
        auto next=ram;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if (a>next.bytes_.size() || n>next.bytes_.size()-a
                || to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        if (!admit(0x1896a,0xe,"69dcf1cf1f12709eb747877f82019218bfb751409874af058f0a686ba589bb0d")
            || !admit(0x18892,1,"6e340b9cffb37a989ca544e6bb780a2c78901d3fb33738768511a30617afa01d"))
            return false;
        next.longword(0x170f6,next.long_at(0x170f6)+4);
        ram=std::move(next);
        return true;
    }

    // Repeat the stable, stationary service path at one host VBL per pass.
    // A changed cursor, active animation or timeout remains a boundary.
    [[nodiscard]] static bool project_foreground_repeat_services(AtariReloadRam& ram) {
        if (!ram.startup_foreground_idle_poll_projected_ || !ram.read(0x13f36,2)
            || ram.word(0x13f36)!=0) return false;
        auto next=ram;
        if (!project_foreground_clock_tick(next)) return false;
        next.startup_foreground_idle_poll_projected_=false;
        next.startup_foreground_services_projected_=false;
        if (!project_foreground_idle_services(next)) return false;
        ram=std::move(next);
        return true;
    }

    // Source console path. An initial uppercase C toggles the word at
    // $13f36 and waits at $172ee. Other characters return to $1722a.
    // While waiting, only another uppercase C exits the wait.
    [[nodiscard]] static std::optional<bool> project_foreground_console_key(
        AtariReloadRam& ram, unsigned ascii, bool waiting) {
        if (ascii > 0x7f || (!waiting && ascii == 0)) return std::nullopt;
        auto next=ram;
        if (!waiting) {
            if (!project_foreground_idle_poll(next,true)) return std::nullopt;
        } else if (!next.startup_foreground_idle_poll_projected_ || next.callback_pending_) {
            return std::nullopt;
        }
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if (a>next.bytes_.size() || n>next.bytes_.size()-a
                || to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        if (!admit(0x172dc,0x22,"b7064a3f116df43c3f6ed3bf2d7267a8642ab4e7083df65c864bebefa5d63fba")
            || !next.read(0x13f36,2)) return std::nullopt;
        if (waiting && next.word(0x13f36)!=0x0101) return std::nullopt;
        if (!waiting && next.word(0x13f36)!=0) return std::nullopt;
        if (!waiting && ascii==0x43) next.word_at(0x13f36,0x0101);
        ram=std::move(next);
        return waiting ? ascii!=0x43 : ascii==0x43;
    }

    [[nodiscard]] static std::optional<AtariStartupMapCursorReceipt> project(AtariReloadRam& ram) {
        if(!ram.startup_numeric_projected_ || !ram.startup_random_seeded_
            || ram.startup_map_blocks_completed_!=8 || ram.startup_cursor_projected_
            || ram.callback_pending_) return std::nullopt;
        auto next=ram;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if(a>next.bytes_.size() || n>next.bytes_.size()-a) return false;
            if(to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        if(!admit(0x17206,0x0a,"96698d5c23a40388b3eff79fadb602a6092a9309e8461ae357c9a751c18a9704")
            || !next.read(0x2c056,4) || next.long_at(0x2c056)!=0x71100
            || !next.read(0xb78e,4) || !next.read(0x17fc2,2) || !next.read(0x17fc8,2)
            || !next.read(0x17fd3,0x12) || !next.read(0x170f4,2)
            || next.word(0x17fc2)!=320 || next.word(0x17fc8)!=96
            || next.bytes_[0x17fd3]!=0 || next.bytes_[0x17fd4]!=1
            || next.word(0x170f4)!=1)
            return std::nullopt;
        constexpr std::uint32_t destination=0x748f0;
        std::array<std::uint8_t,256> background{};
        for(unsigned row=0;row<16;++row)
            std::copy_n(next.bytes_.begin()+destination+row*160,16,background.begin()+row*16);
        if(to_hex(sha256(background))!="190d9841fafede2748cac5bc4dd499595507ec76626d8ba21db4fdb73e5e4b1c")
            return std::nullopt;
        for(unsigned row=0;row<16;++row)
            std::fill_n(next.owned_.begin()+destination+row*160,16,1);
        AtariStartupCursorState cursor{next.word(0x17fc2),next.word(0x17fc8),
            next.long_at(0x17fd6),next.bytes_[0x17fd3],next.bytes_[0x17fd4]};
        const auto drawn=AtariStartupCursorProjection::project(next,cursor);
        if(!drawn || drawn->destination!=destination) return std::nullopt;
        const std::array<std::uint8_t,2> cursor_flags{cursor.drawn,cursor.enabled};
        next.store(0x17fd3,cursor_flags);
        // $171fc copies the score; $17206 compares the immediate 5
        // against $170f4 and takes the branch to $17224.
        const auto score=next.long_at(0xb78e);
        if(next.long_at(0x17202)!=0x1426c) return std::nullopt;
        next.longword(next.long_at(0x17202),score);
        ram=std::move(next);
        return AtariStartupMapCursorReceipt{0x17224,*drawn,score};
    }
};

} // namespace eon
