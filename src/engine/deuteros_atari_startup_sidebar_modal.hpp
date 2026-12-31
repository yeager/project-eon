#pragma once

#include "engine/deuteros_atari_startup_map_to_cursor.hpp"
#include "engine/deuteros_atari_vbl_timer_score.hpp"
#include "engine/deuteros_atari_startup_numeric.hpp"
#include "engine/deuteros_atari_startup_production_graphics.hpp"

namespace eon {

// The first sidebar action enters a modal selection loop. This receipt stops
// at the button waits; the subsequent selection and simulation are separate.
class AtariStartupSidebarModalProjection {
public:
    [[nodiscard]] static bool open_teams(AtariReloadRam& ram) {
        auto next=ram;
        if (!dispatch_production(next,false,false,false,true)
            || !source_hash(next,0x21814,0x38,"268589cbf6e8dd3e1fdf2b064d832e6a9f5166b6976146f4479c3cbdb33dd773")
            || !source_hash(next,0x2186c,0x60,"b94f898c411caf689e07a1b45bb948222d5b7437cc06683def7ec21636905d9e")
            || !source_hash(next,0x19458,4,"0337f9155d5343e253a4a15b62a7c181d7ed312674728fcefa207e967c816657")
            || next.long_at(0x19458)!=0x21814 || !value(next,0x11d48,1,0)) return false;
        next.longword(0x11d28,0x11e04); next.longword(0x11d3c,0x11e04);
        next.longword(0x11d2c,0x11e0a);
        const std::array<std::uint8_t,1> zero{0},one{1},minus{0xff};
        next.store(0x20bf4,zero); next.store(0x1433a,one); next.store(0x13e86,one);
        next.store(0x20bfa,one); next.store(0x20bf6,zero); next.store(0x258a2,minus);
        next.word_at(0x11e08,0); next.longword(0x11d30,0); next.word_at(0x20bf0,0);
        next.longword(0x20c00,0x197f6); next.word_at(0x1aea6,6); next.longword(0x1a416,0x197f6);
        if (!AtariStartupProductionGraphicsProjection::project_teams_panel(next)
            || !draw_training_cursor(next)) return false;
        ram=std::move(next);
        return true;
    }

    [[nodiscard]] static bool click_first_bay(AtariReloadRam& ram) {
        auto next=ram;
        if (!dispatch_production(next,false,false,false,false,true)
            || !return_first_team_from_bay(next)) return false;
        const std::array<std::uint8_t,1> one{1};
        next.store(0x13e86,one); next.store(0x20bfa,one);
        next.word_at(0x2a49a,3); next.word_at(0x1aea6,6);
        if (!AtariStartupProductionGraphicsProjection::project_teams_panel(next)
            || !draw_training_cursor(next)) return false;
        ram=std::move(next);
        return true;
    }

    // The $197f6 bay grid and supported sidebar entries.
    // Swaps with other team records remain separate boundaries.
    [[nodiscard]] static bool move_teams_cursor(AtariReloadRam& ram,unsigned x,unsigned y) {
        if (!value(ram,0x1a416,4,0x197f6) || !value(ram,0x1aea6,2,6)
            || !value(ram,0x11d2c,4,0x11e0a) || !ram.read(0x11e0a,2)
            || ram.word(0x11e0a)>1 || x>639 || y<7 || y>191) return false;
        auto next=ram;
        if (!AtariStartupCursorProjection::project_move(next,x,y)
            || !source_hash(next,0x197f6,0x1a,"bfbdaf96e19e0c9e0fa936ffec431f6311392b62190d8a2d6b4a62456d49b353")
            || !source_hash(next,0x1a2ee,12,"619405da90298e4090d3af418c5934ad9558556888403ecf4e6ed3e0a3fcc0ce")
            || !source_hash(next,0x1a97c,0x3e,"c3c04a8f6961bb1898d445010b559bd3820a4357a7f029d6ab6c1d7c383e64ff"))
            return false;
        const bool bay=x>=145 && x<=272 && y>=60 && y<167;
        const unsigned bay_row=bay ? (y-60U)/28U : 0U;
        unsigned bay_action=0;
        if (bay) {
            if (!source_hash(next,0x1a740,0xfc,"3d1836c54b6442badb171ed5d6d7ce9ed3166c3f99af7a41e74ff423df96653d"))
                return false;
            const auto at=0x11e0aU+2U*bay_row;
            if ((!next.read(at,2) && !source_hash(next,at,2,
                    "96a296d224f285c67bee93c30f8a309157f0daa35dc5b87e410b78630a09cfc7"))
                || !next.read(at,2)) return false;
            const auto team=next.word(at);
            if (team>1 || (team && (bay_row || !next.read(0x117c2,1) || !(next.bytes_[0x117c2]&0xc0U))))
                return false;
            bay_action=team ? 174U : 129U;
        }
        const bool production=x<33 && y>=88 && y<104;
        const bool active=x<33 && y>=16 && y<32;
        const bool training=x<33 && y>=136 && y<152;
        const bool teams=x<33 && y>=152 && y<168;
        const auto inactive=AtariStartupMapToCursorProjection::inactive_right_sidebar(x,y);
        if (x<82 && !active && !production && !training && !teams && !inactive) return false;
        if (active && (!source_hash(next,0x1a576,0x2c,"958fa568cf90b5c06ce992c99a4e1d08fffcffdf4fe19a69f9872f1d18b23545")
            || !source_hash(next,0x1a5a2,0x38,"ed77ca2d7845ca7a30198a6d39fe5e591876ec7710a48f5adc09c1111d5ba5bc")
            || !source_hash(next,0x1963c,6,"018b3160cfa4dfe3b5d17e0d75858bc6b29310b0218cec79d36c974377f59d77")
            || !next.read(0xb01a,4) || next.long_at(0xb01a)!=0xb008
            || !source_hash(next,0xb008,2,"0c85b39d1274655a177d66ec7ccffed81b45d06c4105d61207f36ff51c542499"))) return false;
        if ((inactive || training) && (!source_hash(next,0x1a680,0x76,"688593a4d4ff7514e7107c1ae4d82f670f13d0d76c9097a6ce77519131f04d4c")
            || !source_hash(next,0x1a412,4,"f1c78ccc70a7fe1f35d77bc7c58186c3c04aec164b564c3c626b1f6f23b77581")
            || !source_hash(next,0x1967e,0x3c,"7293bb542eaaafc6214fc9756b91c177fc3bf712fb8f3688ecb97c570600ad3c")
            || !source_hash(next,0xb020,4,"e75407f9270a4a413b0f73b224e70c948491e62d809174047e697f5aa74c72fb")
            || !source_hash(next,0xb01e,2,"5e5c0068d905404b460383a94fd59017c4628df6432916ffcf3be3ada4be7f5d")
            || next.long_at(0x1a412)!=0x1967e || next.long_at(0x1967e)!=0xb020
            || next.long_at(0xb020)!=0xb01e
            || (inactive && (next.word(0xb01e)&(1U<<*inactive)))
            || (training && (!(next.word(0xb01e)&64U)
                || !source_hash(next,0x19662,0x1c,"4663b8959a0bc6828d5b907f2341f98cc779305068704d43a398ae0436af3562")
                || next.word(0x1966e)!=10)))) return false;
        const unsigned action=active ? 26U : bay ? bay_action
            : production ? 13U : training ? 15U : teams ? 18U : 0U;
        next.word_at(0x1a404,bay ? bay_row+1U : training ? 6 : production ? 0 : teams ? 8 : inactive ? *inactive : 0);
        next.word_at(0x1a402,active ? 1 : bay ? 54 : production ? 9 : training ? 15 : teams ? 17 : 0);
        next.word_at(0x2a498,active ? 4 : bay ? 3 : (production || training || teams || inactive) ? 1 : 3);
        if (next.long_at(0x1a3f6)!=action) {
            constexpr const char* tables[]={"962294ca51a4cc1f51de1d20d2e930e7794d47e557cf6be95dc0f3c5795b7e11",
                "d66c348107e517e70ad71df7800e8e2437acf536410a0829c6636a9ed9390555",
                "579b9e1ea34e64fdfe9d0859d812718a7fef411a8e49b0b48c4d6d1dfa869c44"};
            constexpr unsigned src[3][5]={{0x148c6,0x15119,0x14ec7,0x14897,0x1480c},
                {0x148ec,0x151fc,0x14f8f,0x148b1,0x1480c},
                {0x148e4,0x15204,0x14f99,0x1489e,0x1480c}};
            constexpr const char* english_hashes[]={
                "957d6ff47803eea4a20c7f850b425a70563845a2828914543de8a25630c0cb0a",
                "4e74b63c7c8224be2bd6108adaf48781fc6a9d83be6c62c6cb331beb98b98e11",
                "1215082341fd0c64dda5c4a6724a963f48015957c0447d8d6384845cc9d43bb0",
                "3126af41ec013c9a828df999894d29cfbd68046fe80a75bf996e599697749191"};
            const auto lang=next.selection_-1;
            const unsigned which=action==18 ? 0 : action==174 ? 1 : action==129 ? 2 : 3;
            constexpr const char* empty_hashes[]={
                "fb1dc3427b3fc665573d2db6a6ed9dc0b4e0590089188275fabfd0f554d6d46b",
                "681f5680127f71cdd6e73c2975beccae09aa1fb2745e38dd755a3ce2946aec8b",
                "dd4f708a48d0aeb3dcecd7576b1591c087326e75bd1db63216c9de11fb68dcd9"};
            constexpr unsigned training_src[]={0x1487c,0x14893,0x14880};
            constexpr unsigned advance_src[]={0x148f3,0x14922,0x1491c};
            constexpr const char* advance_hash[]={
                "193c880949cd97198ee4b7c58d9296f562de6b15e920ffcd41a5b93d19a13dd3",
                "1fbf699b1f83147e3f0f938908ccdc4c44a5df97f47e746a77ec89777939c7bd",
                "6c52feed62ebcd265df192e526e552d00387aae04f92b7cabdc96a554e88e859"};
            constexpr const char* training_hash[]={
                "ab200ba809c13e9e5ae4ea670ee24862780f4335c89e87b62d115e524c83d151",
                "1d7f662a70696b73e9e9da38b9f203b4926aa609496370befda23841085cff46",
                "9aecddc525a223f298c6316378f8e3fe2514211ec30c7b370d588a862dbe76bb"};
            constexpr const char* localized_hashes[2][4]={
                {"4eb3f1a582e635fad4b9b4ffa210fa6ce7edb01cb78e23c2994497d92612746f",
                 "60539145873fb87a4039c3ee9337515e4d013e646bc9d511b6ce0642a0d3438d",
                 "7abf0844a7f4a6a31364b57be6fad80667ecab465ba52095a35ab3eb11ed3087",
                 "53aad5ebbf88a304840c55ca3caaccc191b2ffcbe4cd8867e7f9d825ae0c10b0"},
                {"3fbb203b1c50ea64417ab8c0685876a81a11dd9d542b92c57635245cb1292b82",
                 "97dc5b9e572fddbae6d8ce1030e1e4745b3b493759d15e70530ea2f0942af27f",
                 "77e27c9bcc2744db337c511efd4b9d7d5d4999e0a5cc7295bbf8804a6ef32bc5",
                 "a3a0d2f9dc0e1fc8bf85e41f99d4b65d8c936147af160bb15e6f5eca403e7307"}};
            if (lang>2 || !source_hash(next,0x144cc,0x200,tables[lang])
                || !source_hash(next,src[lang][4],0x80,empty_hashes[lang])
                || (training && !source_hash(next,training_src[lang],0x80,training_hash[lang]))
                || (active && !source_hash(next,advance_src[lang],0x80,advance_hash[lang]))
                || (action && !training && !active && !source_hash(next,src[lang][which],0x80,
                    lang ? localized_hashes[lang-1][which] : english_hashes[which])))
                return false;
            next.longword(0x1a3f6,action);
            if (action && !AtariStartupMapToCursorProjection::project_sidebar_sound_42(next)) return false;
            for(unsigned index:{1U,training ? 10U : action}) {
                if (!index) continue;
                const auto t=AtariStartupTextCommandProjection::string(next.bytes_,next.owned_,index,next.selection_);
                if (!t) return false;
                for(const auto& w:t->writes) next.store(w.address,std::span(&w.value,1));
                next.longword(0x178dc,t->cursor); next.longword(0x178e0,t->line_start);
                next.longword(0x178d4,t->foreground); next.longword(0x178d8,t->background);
            }
        }
        ram=std::move(next);
        return true;
    }

    struct FirstBayReturn {
        std::uint16_t queue, bay, assignment;
        std::uint8_t team_flags, status, closing;
    };

    [[nodiscard]] static std::optional<FirstBayReturn> project_first_bay_return(FirstBayReturn s) {
        if (s.queue!=0 || s.bay!=1 || s.assignment!=3 || s.team_flags!=0x41
            || (s.status!=5 && s.status!=4) || s.closing!=0) return std::nullopt;
        // $21b50 exchanges the two words. The team record is unchanged.
        s.queue=1; s.bay=0;
        return s;
    }

    // $21b22 returns the selected occupied bay to the current empty
    // Production queue. This is the observed first team and first bay only.
    // The panel must have admitted the source hit before this command runs.
    [[nodiscard]] static bool return_first_team_from_bay(AtariReloadRam& ram) {
        if (ram.callback_pending_ || !value(ram,0x1a416,4,0x197f6)
            || !value(ram,0x1a3f6,4,174) || !value(ram,0x1a402,2,54)
            || !value(ram,0x1a404,2,1) || !value(ram,0x17fce,2,1)
            || !value(ram,0x11d1e,4,0x11dc6) || !value(ram,0x11d2c,4,0x11e0a)
            || !value(ram,0x11dc6,2,0) || !value(ram,0x11e0a,2,1)
            || !value(ram,0x117c2,1,0x41)
            || (!value(ram,0x117c5,1,5) && !value(ram,0x117c5,1,4))
            || !value(ram,0x117c8,2,3) || !value(ram,0x11d48,1,0)
            || !value(ram,0x1aea6,2,6)) return false;
        auto next=ram;
        if (!source_hash(next,0x21a3e,0x12a,"21b12a2c1e60580e5dc64a347e82484828c6a8c9126031a74b79cafee2d334ff")
            || !source_hash(next,0x2833e,0x5c,"5db98b2792654c05037547798c5dbb717490beda4b35aa27db092652aa2be937")
            || !source_hash(next,0x194ec,4,"358da9fbe199c24af31fa71c232f2392a07bf76368de5132e86361a2f8c78882")
            || !source_hash(next,0x197f6,0x1a,"bfbdaf96e19e0c9e0fa936ffec431f6311392b62190d8a2d6b4a62456d49b353")
            || next.long_at(0x194ec)!=0x21a3e
            || (!next.read(0x14374,2) && !source_hash(next,0x14374,2,
                "96a296d224f285c67bee93c30f8a309157f0daa35dc5b87e410b78630a09cfc7"))
            || next.word(0x14374)==1) return false;
        const auto result=project_first_bay_return({next.word(0x11dc6),next.word(0x11e0a),
            next.word(0x117c8),next.bytes_[0x117c2],next.bytes_[0x117c5],next.bytes_[0x11d48]});
        if (!result) return false;
        next.word_at(0x11e0a,result->bay);
        next.word_at(0x11dc6,result->queue);
        ram=std::move(next);
        return true;
    }

    // Read-only admission check for the first available Production project.
    // A false result follows the $1d172 insufficient-stock branch.
    [[nodiscard]] static std::optional<bool> first_production_stock(const AtariReloadRam& ram) {
        if (ram.callback_pending_ || ram.startup_production_training_steps_!=25
            || !production_training_state(ram) || !value(ram,0x11d1e,4,0x11dc6)
            || !value(ram,0x11d16,4,0x11d84) || !value(ram,0x11e12,2,2)
            || !ram.read(0x11d86,32)) return std::nullopt;
        const auto matches=[&](unsigned a,unsigned n,const char* hash) {
            return a<=ram.bytes_.size() && n<=ram.bytes_.size()-a
                && to_hex(sha256(std::span(ram.bytes_).subspan(a,n)))==hash;
        };
        if (!matches(0x1cfaa,0x14e,"3cce99808ced4976e07fafbb4c4a40aef62db17805d1b3dec2b41ce18a114784")
            || !matches(0x1d172,0x3e,"c6326b56c9c81213cb80c165604ba30a8919a1c902803ad1ba49739f009ab7a3")
            || !matches(0x11e54,0x50,"c296e735ba1610f54e5e7a676ed1c4c98d166a08c8789b7cbaee04b35983696d"))
            return std::nullopt;
        for (unsigned i=0;i<16;++i)
            if (ram.word(0x11d86+2*i)<ram.word(0x11e80+2*i)) return false;
        return true;
    }

    // State projection of the second Training plus button ($1c4aa).
    // The modal's drawing and input dispatch must admit the click separately.
    // Only the first allocation from the initial personnel pool is supported.
    [[nodiscard]] static bool allocate_first_production_team(AtariReloadRam& ram) {
        // $1c4aa permits repeated presses before the training timer starts.
        // Each press transfers one person into the second queue.
        if (!ram.callback_pending_ && ram.startup_production_training_steps_==1
            && ram.read(0x11d5c,2) && ram.word(0x11d5c)<100
            && value(ram,0x11d66,2,0) && ram.read(0x11d54,4)
            && ram.long_at(0x11d54)==ram.startup_production_training_base_-ram.word(0x11d5c)
            && (ram.startup_production_training_base_==6000
                || (ram.read(0x117c4,1) && unsigned(ram.bytes_[0x117c4])+ram.word(0x11d5c)<200))) {
            auto next=ram;
            next.longword(0x11d54,next.long_at(0x11d54)-1);
            next.word_at(0x11d5c,next.word(0x11d5c)+1);
            ram=std::move(next);
            return true;
        }
        if (!ram.callback_pending_ && ram.startup_production_training_steps_==25
            && production_training_state(ram) && value(ram,0x11dc6,2,1)
            && value(ram,0x11dc8,2,0) && value(ram,0x117c2,1,0x41)
            && ram.read(0x117c4,1) && ram.bytes_[0x117c4]<200
            && ram.read(0x11d54,4) && ram.long_at(0x11d54)>0
            && value(ram,0x11d5c,2,0) && value(ram,0x11d66,2,0)) {
            auto next=ram;
            if (!source_hash(next,0x1c4aa,0x64,
                "e1bae6d7d66ebaf582217f56403fa9a45c7c8e7b0412402c68f0af020f4a5436")
                || !source_hash(next,0x1b0c4,0x66,
                "c7ee890db29217663664b1dc1a06459c2de7b5278f1f62519b729685fcdd3ba2")) return false;
            next.startup_production_training_base_=next.long_at(0x11d54);
            next.longword(0x11d54,next.long_at(0x11d54)-1);
            next.word_at(0x11d5c,1);
            next.startup_production_training_steps_=1;
            ram=std::move(next);
            return true;
        }
        if (ram.callback_pending_ || ram.startup_production_training_steps_
            || !ram.read(0x13f30,1) || ram.bytes_[0x13f30]<4
            || !value(ram,0x11d54,4,6000) || !value(ram,0x11d5a,2,0)
            || !value(ram,0x11d5c,2,0) || !value(ram,0x11d66,2,0)
            || !value(ram,0x11dc6,2,0)) return false;
        auto next=ram;
        if (!source_hash(next,0x1c4aa,0x64,"e1bae6d7d66ebaf582217f56403fa9a45c7c8e7b0412402c68f0af020f4a5436")
            || !source_hash(next,0x1aff8,0x246,"6a7a11403b8ac898f0cabc636e32d0479610fdaec231e8408adc67f8bd47c1b8")
            || !source_hash(next,0x1aef8,0x50,"29c49366e2df89f1b39c0a66b00bf8cca0fe765301923b6873b5f4bc143aeaa3")
            || !source_hash(next,0x1af48,0x18,"81d6944de544ef1bf35036193acd90616f4b0828b0e23ed07bf668e6c2ce21cc")
            || !source_hash(next,0x1af98,0x60,"dd5db56fc41c5ef360331264a99ded66b54e3cc7f101ad5e3b8528db09226eab")
            || !source_hash(next,0xb7f7,22,"6a4875ddaceaa91fb3369f0f6d962f77442daf1b1d97733457d12bcabdf79441")
            || !source_hash(next,0x1af60,0x18,"241aa7e5127712ab02568052585c4d146ddcad075b8097539f35e59fb2df63db")
            || !source_hash(next,0x117c2,8,"af5570f5a1810b7af78caf4bc70a660f0df51e42baf91d4de5b2328de0e83dfc")
            || !source_hash(next,0x28758,2,"96a296d224f285c67bee93c30f8a309157f0daa35dc5b87e410b78630a09cfc7")
            || !source_hash(next,0x1e684,3,"709e80c88487a2411e1ee4dfb9f22a861492d20c4765150c0c794abd70f8147c")
            || !source_hash(next,0x11d84,2,"96a296d224f285c67bee93c30f8a309157f0daa35dc5b87e410b78630a09cfc7")
            || !next.read(0xb80e,2) || next.word(0xb80e)>=170 || next.bytes_[0x1af64]!=6)
            return false;
        // $1c4b0 transfers one person from the available population.
        next.longword(0x11d54,5999);
        next.word_at(0x11d5c,1);
        next.startup_production_training_base_=6000;
        next.startup_production_training_steps_=1;
        ram=std::move(next);
        return true;
    }

    // The modal wait continues to receive the VBL timer interrupt.
    [[nodiscard]] static bool timer_tick(AtariReloadRam& ram) {
        if (ram.callback_pending_) return false;
        auto next=ram;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if (next.read(a,n)) return true;
            if (a>next.bytes_.size() || n>next.bytes_.size()-a
                || to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        constexpr const char* z1="6e340b9cffb37a989ca544e6bb780a2c78901d3fb33738768511a30617afa01d";
        constexpr const char* z2="96a296d224f285c67bee93c30f8a309157f0daa35dc5b87e410b78630a09cfc7";
        if (!admit(0x18962,0xb4,"0c4400826d80c1a0a0410a56d46c5cea845bcf15298f3097ef44d5b9382a91b8")
            || !admit(0x18892,1,z1) || !admit(0xb788,2,z2)
            || !admit(0xb78a,4,"df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119")
            || !admit(0x1888e,2,z2) || !admit(0x1885e,1,z1)
            || !admit(0xb792,100,"30bc96aab67785cfcdfe19f9ea3e6010afbdff4f1a3e4b19e4e437e4a2511b41"))
            return false;
        // $18898 advances this clock before the timer callback. The
        // production RNG reads it separately from $170f6.
        if (!next.read(0x18850,4)) return false;
        next.longword(0x18850,next.long_at(0x18850)+4U);
        const auto timer=AtariVblTimerScoreProjection::project(0x18962,next.bytes_,next.owned_);
        if (!timer) return false;
        for (const auto& w:timer->writes) next.store(w.address,std::span(&w.value,1));
        ram=std::move(next);
        return true;
    }

    [[nodiscard]] static bool service_second_time_step(AtariReloadRam& ram) {
        if (!value(ram,0x1885d,1,1) || !value(ram,0xb7f6,1,1)
            || !value(ram,0x13f30,1,1) || !value(ram,0x1b450,1,1)
            || !value(ram,0x2807a,2,8) || ram.callback_pending_) return false;
        auto next=ram;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if (a>next.bytes_.size() || n>next.bytes_.size()-a
                || to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        if (!admit(0x1b240,0x164,"c3ceb9e8db1d7b61888abc067771e08f28b9fd1f8e9bc9c91fae20d1dead5099")
            || !(next.startup_research_training_steps_
                ? admit_research_record(next,"62f4563f5ca717f91e29e86b4502b4fd1ad6f7446f079bd96b189a9143312460")
                : admit(0x11d54,0x100,"62f4563f5ca717f91e29e86b4502b4fd1ad6f7446f079bd96b189a9143312460"))
            || !admit(0x14398,32,"e72f6f004b666643f7dae2c05c73861becbf8a91bfc501a1f7c533d3f5db8efa")
            || !value(next,0x11d6e,2,0xff) || !value(next,0x11d6d,1,1)
            || !value(next,0x11d81,1,0x80) || !value(next,0x11d83,1,0x80))
            return false;
        // $1b2f4 selects the random branch for eight zero counters.
        // The upper eight bits of $11d6e are clear, so those slots skip.
        for (unsigned i=0;i<8;++i) {
            const auto at=0x11d70U+2U*i;
            if (!value(next,at,2,0)) return false;
            const auto random=AtariStartupRandomProjection::step(next,0);
            if (!random) return false;
            const auto multiplier=next.word(0x14398U+2U*i)&0xffU;
            const auto counter=static_cast<std::uint16_t>(
                ((random->d0&0x7fffU)*multiplier)|0x8032U);
            next.word_at(at,counter);
        }
        const std::array<std::uint8_t,1> zero{0};
        next.store(0x11d81,zero); next.store(0x11d83,zero);
        const std::array<std::uint8_t,1> two{2}; next.store(0x13f30,two);
        if (!AtariStartupNumericProjection::refresh(next)) return false;
        next.store(0x1885d,zero);
        ram=std::move(next);
        return true;
    }

    [[nodiscard]] static bool service_third_time_step(AtariReloadRam& ram) {
        if (!value(ram,0x1885d,1,1) || !value(ram,0xb7f6,1,1)
            || !value(ram,0x13f30,1,2) || !value(ram,0x1b450,1,1)
            || !value(ram,0x2807a,2,8) || !value(ram,0x11d81,1,0)
            || !value(ram,0x11d83,1,0) || !ram.read(0x11d54,0x100)
            || ram.callback_pending_) return false;
        auto next=ram;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if (a>next.bytes_.size() || n>next.bytes_.size()-a
                || to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        if (!admit(0x1b240,0x164,"c3ceb9e8db1d7b61888abc067771e08f28b9fd1f8e9bc9c91fae20d1dead5099")
            || !admit(0x1b754,0x2fc,"f7677d8f893989e022bfd270783e9cd4dd8dc66becb3f6e99287fcd3b5d6d5e8")
            || !admit(0x1be1a,0x1a4,"7bd19af33d27d7bab0eb2f5bcc58647d67bd20ad639ddde9a447837cc3e5b3f8")
            || !admit(0xb810,98*0xf6,"e5ea10f810e4012f16cce65d5ebca86b3abc962d996acb77bc2c14968b43e415")
            || !admit(0x12376,98*0x18,"f81c4fa3aa1ad49efe00502d9d9a92330a660f1b0325d9184f23bf478e96e22e"))
            return false;
        // Only the eight initialized words differ from the cold production
        // record. Check the remaining bytes before accepting that record.
        auto record=std::vector<std::uint8_t>(next.bytes_.begin()+0x11d54,next.bytes_.begin()+0x11e54);
        for (unsigned i=0;i<8;++i)
            if (!(next.word(0x11d70+2*i)&0x8000U)) return false;
        std::fill_n(record.begin()+0x1c,16,0);
        normalize_research_record(next,record);
        if (to_hex(sha256(record))!="5b58543dc534872a606f6bb128e191f2978cf615abd5b65a7645ee5142db670b"
            || !value(next,0x11d6e,2,0xff) || !value(next,0x11d6d,1,1)) return false;
        const std::array<std::uint8_t,1> half{0x80},three{3},zero{0};
        next.store(0x11d81,half); next.store(0x11d83,half);
        next.store(0x13f30,three);
        if (!AtariStartupNumericProjection::refresh(next)) return false;
        next.store(0x1885d,zero);
        ram=std::move(next);
        return true;
    }

    [[nodiscard]] static bool service_fourth_time_step(AtariReloadRam& ram) {
        if (!value(ram,0x1885d,1,1) || !value(ram,0xb7f6,1,1)
            || !value(ram,0x13f30,1,3) || !value(ram,0x1b450,1,1)
            || !value(ram,0x2807a,2,8) || !value(ram,0x11d81,1,0x80)
            || !value(ram,0x11d83,1,0x80) || !ram.read(0x11d54,0x100)
            || ram.callback_pending_) return false;
        auto next=ram;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if (a>next.bytes_.size() || n>next.bytes_.size()-a
                || to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        if (!admit(0x1b240,0x164,"c3ceb9e8db1d7b61888abc067771e08f28b9fd1f8e9bc9c91fae20d1dead5099")
            || !admit(0x14398,32,"e72f6f004b666643f7dae2c05c73861becbf8a91bfc501a1f7c533d3f5db8efa")
            || !admit(0xb810,98*0xf6,"e5ea10f810e4012f16cce65d5ebca86b3abc962d996acb77bc2c14968b43e415")
            || !admit(0x12376,98*0x18,"f81c4fa3aa1ad49efe00502d9d9a92330a660f1b0325d9184f23bf478e96e22e"))
            return false;
        auto record=std::vector<std::uint8_t>(next.bytes_.begin()+0x11d54,next.bytes_.begin()+0x11e54);
        std::fill_n(record.begin()+0x1c,16,0);
        normalize_research_record(next,record);
        if (to_hex(sha256(record))!="62f4563f5ca717f91e29e86b4502b4fd1ad6f7446f079bd96b189a9143312460"
            || !value(next,0x11d6e,2,0xff) || !value(next,0x11d6d,1,1)) return false;
        // $1b312..$1b344 subtracts the source coefficient and adds it
        // to the corresponding production sum. Underflow needs another
        // RNG branch and remains outside this receipt.
        for (unsigned i=0;i<8;++i) {
            const auto at=0x11d70U+2U*i, sum=0x11d86U+2U*i;
            const auto counter=next.word(at);
            const auto coefficient=next.word(0x14398U+2U*i)>>8U;
            if (!(counter&0x8000U) || (counter&0x7fffU)<coefficient
                || next.word(sum)!=0) return false;
            next.word_at(at,((counter&0x7fffU)-coefficient)|0x8000U);
            next.word_at(sum,coefficient);
        }
        const std::array<std::uint8_t,1> zero{0},four{4};
        next.store(0x11d81,zero); next.store(0x11d83,zero); next.store(0x13f30,four);
        if (!AtariStartupNumericProjection::refresh(next)) return false;
        next.store(0x1885d,zero);
        ram=std::move(next);
        return true;
    }

    [[nodiscard]] static bool service_following_time_step(AtariReloadRam& ram) {
        if (!ram.read(0x13f30,1) || !ram.bytes_[0x13f30]
            || !value(ram,0x1885d,1,1) || !value(ram,0xb7f6,1,1)
            || !value(ram,0x1b450,1,1) || !value(ram,0x2807a,2,8)
            || !ram.read(0x1885e,1) || ram.bytes_[0x1885e]>1
            || !ram.read(0x11d54,0x100) || ram.callback_pending_) return false;
        const auto phase=ram.bytes_[0x13f30];
        if (!ram.read(0x11d81,1) || (ram.bytes_[0x11d81]!=0 && ram.bytes_[0x11d81]!=0x80))
            return false;
        const bool carry=ram.bytes_[0x11d81]==0x80;
        if (!value(ram,0x11d83,1,carry ? 0x80 : 0)) return false;
        auto next=ram;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if (a>next.bytes_.size() || n>next.bytes_.size()-a
                || to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        if (!admit(0x1b240,0x164,"c3ceb9e8db1d7b61888abc067771e08f28b9fd1f8e9bc9c91fae20d1dead5099")
            || !admit(0x14398,32,"e72f6f004b666643f7dae2c05c73861becbf8a91bfc501a1f7c533d3f5db8efa")
            || !admit(0xb810,98*0xf6,"e5ea10f810e4012f16cce65d5ebca86b3abc962d996acb77bc2c14968b43e415")
            || !admit(0x12376,98*0x18,"f81c4fa3aa1ad49efe00502d9d9a92330a660f1b0325d9184f23bf478e96e22e"))
            return false;
        auto record=std::vector<std::uint8_t>(next.bytes_.begin()+0x11d54,next.bytes_.begin()+0x11e54);
        std::fill_n(record.begin()+0x1c,16,0);
        std::fill_n(record.begin()+0x32,16,0);
        if (next.startup_production_training_steps_) {
            if (!production_training_state(next)) return false;
            record[0]=0; record[1]=0; record[2]=0x17; record[3]=0x70;
            record[0x08]=record[0x09]=record[0x12]=record[0x13]=0;
            record[0x72]=record[0x73]=0;
            if (next.startup_production_training_steps_==25
                || next.startup_production_training_base_<6000) {
                record[0x31]=0;
                std::fill_n(record.begin()+0x74,4,0);
                record[0x98]=0;
                record[0xb6]=record[0xb7]=0;
            }
        }
        if (next.startup_research_training_steps_) {
            if (!research_training_state(next)) return false;
            record[0]=0; record[1]=0; record[2]=0x17; record[3]=0x70;
            record[0x0a]=record[0x0b]=record[0x14]=record[0x15]=0;
            record[0xb6]=record[0xb7]=0;
        }
        if (to_hex(sha256(record))!=(carry
                ? "62f4563f5ca717f91e29e86b4502b4fd1ad6f7446f079bd96b189a9143312460"
                : "5b58543dc534872a606f6bb128e191f2978cf615abd5b65a7645ee5142db670b")
            || !value(next,0x11d6e,2,0xff) || !value(next,0x11d6d,1,1)) return false;
        for (unsigned i=0;i<8;++i) {
            const auto at=0x11d70U+2U*i, sum=0x11d86U+2U*i;
            const auto counter=next.word(at);
            const auto source=next.word(0x14398U+2U*i);
            const unsigned coefficient=source>>8U, multiplier=source&0xffU;
            if (next.word(sum)>50000) return false;
            if (!carry) continue;
            if (counter&0x8000U) {
                const unsigned remaining=counter&0x7fffU;
                if (remaining>=coefficient) {
                    next.word_at(at,(remaining-coefficient)|0x8000U);
                    next.word_at(sum,std::min<unsigned>(50000,next.word(sum)+coefficient));
                } else {
                    // $1b2da initializes an unmarked counter and skips
                    // the sum on underflow. The RNG table read must be owned.
                    const auto random=AtariStartupRandomProjection::step(next,coefficient);
                    if (!random) return false;
                    next.word_at(at,(random->d0&7U)*multiplier);
                }
            } else if (counter>1) {
                next.word_at(at,counter-1U);
            } else {
                // $1b2f4 reinitializes the marked counter.
                const auto random=AtariStartupRandomProjection::step(next,0);
                if (!random) return false;
                next.word_at(at,((random->d0&0x7fffU)*multiplier)|0x8032U);
            }
        }
        // $1b754 services the selected local order before the seconds
        // event. The $1b452 completion branch is a separate boundary.
        if (next.read(0x11dc8,4) && next.read(0x11dcb,1)
            && next.bytes_[0x11dc9]) {
            if (!value(next,0x11dc6,2,1) || next.bytes_[0x11dc9]!=2
                || next.bytes_[0x11dc8]<1 || next.bytes_[0x11dc8]>3
                || !value(next,0x11dca,1,0x40)
                || !value(next,0x117c2,1,0x41)
                || !source_hash(next,0x1b452,0x140,
                    "dbf424b5e19f61ebd0df19899651241ab06c6dd2b15c12597c090be6fb71095c"))
                return false;
            const unsigned work=((unsigned(next.bytes_[0x117c4])<<1U)*0x40U)/0x321U;
            const unsigned progress=next.bytes_[0x11dcb]+work;
            if (progress>=256 && next.bytes_[0x11dc8]==3) {
                if (!complete_first_production(next)) return false;
            } else {
                next.bytes_[0x11dcb]=static_cast<std::uint8_t>(progress);
                if (progress>=256) ++next.bytes_[0x11dc8];
            }
        }
        const std::array<std::uint8_t,1> fraction{static_cast<std::uint8_t>(carry ? 0 : 0x80)},
            step{static_cast<std::uint8_t>(phase==255 ? 1 : phase+1)},zero{0};
        next.store(0x11d81,fraction); next.store(0x11d83,fraction); next.store(0x13f30,step);
        if (next.bytes_[0x1885e]) {
            // $1b8de clears the seconds event and skips all 170 zero
            // descriptors. A populated descriptor needs its own service.
            if (!admit(0x1b8de,0x6c,"a17633605d407ea17823e645910d684137bda79f6f99d6b5c80b4a4b8b76b3f4"))
                return false;
            const bool active_research=next.startup_research_training_steps_==25
                || (next.startup_research_training_steps_ && value(next,0x11e0a,2,1));
            if (next.startup_production_training_steps_==25
                || next.startup_production_training_base_<6000
                || active_research) {
                const bool research=active_research;
                const std::array<std::uint8_t,8> first{0x41,
                    static_cast<std::uint8_t>(next.word(0xb80e)),0,6,0,0,0,0};
                if (0x117c2U+170*8>next.bytes_.size()) return false;
                auto cold=std::vector<std::uint8_t>(next.bytes_.begin()+0x117c2,
                    next.bytes_.begin()+0x117c2+170*8);
                if (cold[0]!=(research ? 1 : first[0]) || cold[1]!=first[1]
                    || (research ? cold[3]!=10 : (cold[3]!=3 && cold[3]!=4 && cold[3]!=5 && cold[3]!=6))
                    || cold[2]>99 || cold[4]!=0 || cold[5]>15 || cold[6]
                    || (cold[7]!=0 && cold[7]!=3 && !(research && cold[7]==2)
                        && !(cold[7]==1 && next.word(0x11dc6)==1))) return false;
                std::fill_n(cold.begin(),8,0);
                if (to_hex(sha256(cold))!="e5fa86d863f367b89108b44b23ea6b051f772ee32636442cc4dc9f5de35c44d7")
                    return false;
                std::fill_n(next.owned_.begin()+0x117c2,170*8,1);
                // $1b8de services the first Production team on each
                // seconds event. Its low counter is initialized by $17066.
                const auto counter=next.word(0x117c6);
                if (counter) next.word_at(0x117c6,counter-1);
                else {
                    const auto first_random=AtariStartupRandomProjection::step(next,0xffff);
                    if (!first_random) return false;
                    if (next.bytes_[0x117c4])
                        next.bytes_[0x117c4]-=first_random->d0&1U;
                    const auto second_random=AtariStartupRandomProjection::step(next,first_random->d0);
                    if (!second_random) return false;
                    next.word_at(0x117c6,second_random->d0&15U);
                }
            } else if (!admit(0x117c2,170*8,"e5fa86d863f367b89108b44b23ea6b051f772ee32636442cc4dc9f5de35c44d7"))
                return false;
            next.store(0x1885e,zero);
        }
        if (next.startup_production_training_steps_ && !advance_production_training(next))
            return false;
        if (next.startup_research_training_steps_ && !advance_research_training(next))
            return false;
        if (!AtariStartupNumericProjection::refresh(next)) return false;
        next.store(0x1885d,zero);
        ram=std::move(next);
        return true;
    }

    // The first timer expiry runs $1be1a with an initially inactive world.
    // Later simulation states remain a separate evidence boundary.
    [[nodiscard]] static bool service_first_time_step(AtariReloadRam& ram) {
        if (!value(ram,0x1885d,1,1) || !value(ram,0xb7f6,1,1)
            || ram.callback_pending_) return false;
        auto next=ram;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if (a>next.bytes_.size() || n>next.bytes_.size()-a
                || to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        if (!admit(0x1be1a,0x1a4,"7bd19af33d27d7bab0eb2f5bcc58647d67bd20ad639ddde9a447837cc3e5b3f8")
            || !admit(0x1aff8,0x132,"fa4193ab6eaaf4b7ba0654f1da1d5fa00d73323a98637002b1f4b3a34abc6509")
            || !admit(0x1b240,0x164,"c3ceb9e8db1d7b61888abc067771e08f28b9fd1f8e9bc9c91fae20d1dead5099")
            || !admit(0x1b754,0x2fc,"f7677d8f893989e022bfd270783e9cd4dd8dc66becb3f6e99287fcd3b5d6d5e8")
            || !admit(0x1ad26,0x48,"35bcace61ca76f8633642fb2bf1bc5aa70bed57a128764ab5ad3e583def3f47a")
            || !admit(0xb810,98*0xf6,"e5ea10f810e4012f16cce65d5ebca86b3abc962d996acb77bc2c14968b43e415")
            || !admit(0x12376,98*0x18,"f81c4fa3aa1ad49efe00502d9d9a92330a660f1b0325d9184f23bf478e96e22e")
            || !(next.startup_research_training_steps_
                ? admit_research_record(next,"5b58543dc534872a606f6bb128e191f2978cf615abd5b65a7645ee5142db670b")
                : admit(0x11d54,0x100,"5b58543dc534872a606f6bb128e191f2978cf615abd5b65a7645ee5142db670b")))
            return false;
        constexpr const char* z1="6e340b9cffb37a989ca544e6bb780a2c78901d3fb33738768511a30617afa01d";
        constexpr const char* z2="96a296d224f285c67bee93c30f8a309157f0daa35dc5b87e410b78630a09cfc7";
        constexpr const char* z4="df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119";
        for (const auto a:{0x14397U,0x14372U,0x14354U,0x14378U,0x1437eU,
                0x142d0U,0x142d2U,0x142d4U,0x142d6U,0x142d7U,0x14370U,0x1885eU,
                0x13f30U,0x1b450U}) {
            if ((!next.read(a,1) && !admit(a,1,z1)) || !value(next,a,1,0)) return false;
        }
        if ((!next.read(0x1aea6,2) && !admit(0x1aea6,2,z2))
            || (!value(next,0x1aea6,2,0) && !value(next,0x1aea6,2,1))
            || (!next.read(0x2807a,4) && !admit(0x2807a,4,z4))
            || !value(next,0x2807a,4,0)) return false;
        // The two fractional production bytes do not carry on this step.
        const std::array<std::uint8_t,1> half{0x80},one{1},zero{0};
        next.store(0x11d81,half); next.store(0x11d83,half);
        next.store(0x1b450,one); next.store(0x13f30,one);
        next.word_at(0x2807a,8);
        if (!AtariStartupNumericProjection::refresh(next)) return false;
        next.store(0x1885d,zero);
        ram=std::move(next);
        return true;
    }
    [[nodiscard]] static bool enter(AtariReloadRam& ram) {
        if (!ram.startup_foreground_services_projected_ || !ram.startup_foreground_idle_poll_projected_
            || !ram.startup_cursor_projected_ || ram.callback_pending_
            || !value(ram,0x1a3f6,4,26) || !value(ram,0x1a402,2,1)
            || !value(ram,0x17fce,2,1) || !value(ram,0x18888,2,7)
            || !value(ram,0x1885d,1,0) || !value(ram,0x14396,1,0)
            || !value(ram,0x1a422,1,0) || !value(ram,0x2a498,2,4)
            || !value(ram,0x17fd3,1,1) || !value(ram,0x17fd4,1,0)
            || !value(ram,0x2c056,4,0x71100)
            || !ram.read(0x17fc2,2) || !ram.read(0x17fc8,2)
            || ram.word(0x17fc2)>=33 || ram.word(0x17fc8)<16 || ram.word(0x17fc8)>=32)
            return false;
        auto next=ram;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if (a>next.bytes_.size() || n>next.bytes_.size()-a
                || to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        if (!admit(0x1c0d0,0xc4,"c8c307e439b104d5a287ad1386d7e7e6e5138aead0f28de3ed55692c1fa2260e")
            || !admit(0x18e10,0x34,"f48c20665aa7f667391fe4526a321ec404d0a216cf9a1045283756ed32bbe39c")
            || !admit(0x18adc,0x1e,"959f0cd98e327c0074930c7d9a8026f5b4cb9dc88e839186991f30a0eacd3075")
            || !admit(0x1be1a,0x10,"22fa15d3a094b9a5afd1aa5d1e2ec6f63a7afc19bedde83fb843a8d722522d65")
            || !admit(0x18b6a,0x20,"972b54c64d95b17049337ffb96e7a5c98b32f332e4b8e29d59ef6f83578591bb")
            || !admit(0x2ca14,0x68,"783695901b19841b0d8e816d1a2119a9e5475bc27d39dd74f2fdca3e13030bdf")
            || !admit(0x2caf0,0x34,"41aa87ddc4b2652c9d219c70882285878f9d2e77bc52f9cccacabf8e79190bd4")
            || !admit(0x2d052,4,"ab399877f8e8c99dc72876599a963437387b5445a197d0b28e61f34072636678")
            || !admit(0x52472,0x200,"a18db1593b037641377c690477cae64465d33cbe7375ef56ffd0d1e29729557a")
            || !admit(0x18582,0x18,"689f812e5eff42a18f96c0c14c105e0706386c4e93de1642d940fd8a8451fb36")
            || !next.read(0x183f8,256) || !next.read(0x18604,4)
            || !next.read(0x18848,2) || !next.read(0x1c0ce,2)) return false;
        if (!sound_17(next)) return false;
        const auto old=next.long_at(0x18604);
        if (old<0x71100 || old>0x78e00-15*160-16) return false;
        // $18582 disables the cursor and restores its saved 16-row area.
        for (unsigned r=0;r<16;++r)
            next.store(old+r*160,std::span(next.bytes_).subspan(0x183f8+r*16,16));
        const std::array<std::uint8_t,1> zero{0},one{1};
        next.store(0x17fd3,zero); next.store(0x17fd4,one);
        next.startup_cursor_projected_=false;
        next.word_at(0x1a41e,next.word(0x17fc2)+15);
        next.word_at(0x1a420,next.word(0x17fc8));
        next.word_at(0x18894,0); next.longword(0x1a406,0);
        next.store(0x1a422,zero); next.store(0x18b69,zero);
        next.word_at(0x1c0ce,7);
        // $18e10 clears selection 7 using the source tile at (0,64).
        for (unsigned r=0;r<16;++r) for (unsigned col=0;col<3;++col)
            for (unsigned plane=0;plane<4;++plane) {
                const auto dst=0x71100U+(64+r)*160+(col/2)*8+(col&1U)+plane*2;
                const auto src=0x52472U+r*112+col*4+plane;
                next.store(dst,std::span(next.bytes_).subspan(src,1));
            }
        next.word_at(0x18888,1);
        next.word_at(0x18842,next.word(0x18848));
        next.word_at(0x18848,0x38); next.word_at(0x1884a,0x3c);
        next.longword(0x1884c,0x64); next.word_at(0x2807c,0);
        ram=std::move(next);
        return true;
    }

    // $1c10c waits for the first left-button release. $1be1a returns
    // immediately while $1885d is clear, and $1c110 polls for the next press.
    [[nodiscard]] static bool release(AtariReloadRam& ram) {
        if (!value(ram,0x17fce,2,0) || !value(ram,0x18888,2,1)
            || !value(ram,0x1885d,1,0) || ram.callback_pending_) return false;
        ram.word_at(0x2807c,0);
        return true;
    }

    [[nodiscard]] static bool next_press(AtariReloadRam& ram) {
        if (!value(ram,0x17fce,2,1) || !value(ram,0x18888,2,1)
            || !value(ram,0x1885d,1,0) || ram.callback_pending_) return false;
        ram.word_at(0x2807c,0);
        return true;
    }

    [[nodiscard]] static bool position(AtariReloadRam& ram,unsigned x,unsigned y) {
        if (x>638 || y<7 || y>191 || ram.callback_pending_) return false;
        ram.word_at(0x17fc2,x); ram.word_at(0x17fc8,y);
        return true;
    }

    // $1c12a restores the previous selection and cursor before transferring
    // to $18342. The transfer's mouse and foreground services remain pending.
    [[nodiscard]] static bool confirm_prefix(AtariReloadRam& ram) {
        if (!value(ram,0x18888,2,1) || !value(ram,0x1c0ce,2,7)
            || !value(ram,0x17fce,2,1) || !value(ram,0x17fd3,1,0)
            || !value(ram,0x17fd4,1,1) || !ram.read(0x17fc8,2)
            || ram.word(0x17fc8)<7 || ram.word(0x17fc8)>191
            || ram.callback_pending_) return false;
        auto next=ram;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if (a>next.bytes_.size() || n>next.bytes_.size()-a
                || to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        if (!admit(0x18ab6,0x28,"d071ea84dfcd4f70f77d5db4e0a25ae184ba70ed6a5d8c22cb8761bbe9cfe43d")
            || !admit(0x4fa72,0x200,"5f0d4d006f06e430a5c3a60fbe396f24123e14625f37a46b7dc25a11d969552e"))
            return false;
        // $18e10 clears selection 1 with the tile at (0,16).
        for (unsigned r=0;r<16;++r) for (unsigned col=0;col<3;++col)
            for (unsigned plane=0;plane<4;++plane) {
                const auto dst=0x71100U+(16+r)*160+(col/2)*8+(col&1U)+plane*2;
                const auto src=0x4fa72U+r*112+col*4+plane;
                next.store(dst,std::span(next.bytes_).subspan(src,1));
            }
        next.word_at(0x18888,7); next.word_at(0x17fc2,74);
        next.word_at(0x18890,0); next.word_at(0x1884a,0xf690);
        next.longword(0x1884c,1); next.word_at(0x18848,next.word(0x18842));
        AtariStartupCursorState cursor{74,static_cast<std::uint16_t>(next.word(0x17fc8)),0x18502,0,1};
        if (!AtariStartupCursorProjection::project(next,cursor)) return false;
        const std::array<std::uint8_t,2> flags{cursor.drawn,0};
        next.store(0x17fd3,flags);
        ram=std::move(next);
        return true;
    }

    // The enabled Production cell dispatches table entry 9 to $1d25c.
    // The click first runs $2a49c and restores the cursor. Only the
    // observed idle sound driver and saved cursor are admitted.
    [[nodiscard]] static bool open_training(AtariReloadRam& ram) {
        auto next=ram;
        if (!dispatch_production(next,true)
            || !AtariStartupProductionGraphicsProjection::project_training_panel(next)) return false;
        const std::array<std::uint8_t,1> one{1};
        next.store(0x13e86,one); next.word_at(0x1aea6,1);
        next.longword(0x1a416,0x1971a);
        if (!draw_training_cursor(next)) return false;
        ram=std::move(next);
        return true;
    }

    [[nodiscard]] static bool click_training_recruit(AtariReloadRam& ram,bool return_to_pool=false,
        bool research=false) {
        const unsigned index=research ? (return_to_pool ? 27 : 28) : (return_to_pool ? 25 : 26);
        if (!value(ram,0x1a416,4,0x1971a) || !value(ram,0x1a402,2,index)
            || !value(ram,0x1a3f6,4,return_to_pool ? 43 : 44) || !value(ram,0x17fce,2,1)) return false;
        auto next=ram;
        if (research) {
            if (!change_research_queue(next,return_to_pool)) return false;
        } else if (return_to_pool) {
            // $1c466 refuses changes after the countdown starts or when
            // the Production personnel queue is empty.
            if (!source_hash(next,0x1c466,0x44,
                "c36182aa3427accdcebb1c5beacebdadc8a800287b750426fde1989014bb8d13")
                || !next.read(0x11d66,2) || !next.read(0x11d5c,2)) return false;
            if (next.word(0x11d66) || !next.word(0x11d5c)) return true;
            if (!next.read(0x11d54,4) || next.long_at(0x11d54)>=6000
                || next.startup_production_training_steps_!=1) return false;
            next.longword(0x11d54,next.long_at(0x11d54)+1);
            next.word_at(0x11d5c,next.word(0x11d5c)-1);
            if (!next.word(0x11d5c)) {
                if (next.long_at(0x11d54)==6000) {
                    next.startup_production_training_steps_=0;
                    next.startup_production_training_base_=6000;
                } else {
                    next.startup_production_training_steps_=25;
                    next.startup_production_training_base_=6000;
                }
            }
        }
        if (!next.read(0x18604,4) || !next.read(0x183f8,256)
            || !value(next,0x17fd3,1,1)) return false;
        const auto old=next.long_at(0x18604);
        if (old<0x71100 || old>0x78e00-15*160-16) return false;
        for (unsigned r=0;r<16;++r)
            next.store(old+r*160,std::span(next.bytes_).subspan(0x183f8+r*16,16));
        const std::array<std::uint8_t,2> flags{0,1};
        next.store(0x17fd3,flags); next.startup_cursor_projected_=false;
        if ((!research && !return_to_pool && !allocate_first_production_team(next))
            || !AtariStartupProductionGraphicsProjection::project_training_numbers(next)
            || !draw_training_cursor(next)) return false;
        ram=std::move(next);
        return true;
    }

    // $1c4ae and $1c46a transfer one person into or out of the third
    // Training queue. The initial Research team is serviced independently.
    [[nodiscard]] static bool change_research_queue(AtariReloadRam& ram,bool cancel) {
        if (ram.startup_production_training_steps_
            || !value(ram,0x11d54,4,ram.startup_research_training_steps_
                ? 6000U-ram.word(0x11d5e)
                    -(value(ram,0x11e0a,2,1) && ram.read(0x117c4,1) ? ram.bytes_[0x117c4]+1U : 0U)
                : 6000U)
            || !source_hash(ram,0x1c4ae,0x56,"5e62228d9cba46a0210d7cf941e07c176a484f73e6e8a49abe28e80d4d1406e7")
            || !source_hash(ram,0x1c46a,0x40,"2c6df52186fef0abbda2b015d1ec75a2b42c99947cc37fe5011798369095211c")
            || (!ram.read(0x11d5e,2) && !source_hash(ram,0x11d5e,2,
                "96a296d224f285c67bee93c30f8a309157f0daa35dc5b87e410b78630a09cfc7"))
            || (!ram.read(0x11d68,2) && !source_hash(ram,0x11d68,2,
                "96a296d224f285c67bee93c30f8a309157f0daa35dc5b87e410b78630a09cfc7"))
            || (!ram.read(0x11dc6,2) && !source_hash(ram,0x11dc6,2,
                "96a296d224f285c67bee93c30f8a309157f0daa35dc5b87e410b78630a09cfc7"))
            || (!ram.read(0x11e0a,8) && !source_hash(ram,0x11e0a,8,
                "af5570f5a1810b7af78caf4bc70a660f0df51e42baf91d4de5b2328de0e83dfc"))
            || (!ram.read(0xb7f7,1) && !source_hash(ram,0xb7f7,1,
                "6e340b9cffb37a989ca544e6bb780a2c78901d3fb33738768511a30617afa01d"))
            || !ram.read(0x11d68,2)) return false;
        if (ram.word(0x11d68)) return true;
        const auto count=ram.word(0x11d5e);
        if (cancel) {
            if (!count) return true;
            ram.longword(0x11d54,ram.long_at(0x11d54)+1);
            ram.word_at(0x11d5e,count-1);
            if (count==1) ram.startup_research_training_steps_=value(ram,0x11e0a,2,1) ? 25 : 0;
        } else {
            if (count>=40 || (ram.startup_research_training_steps_ && ram.startup_research_training_steps_!=1
                && ram.startup_research_training_steps_!=25))
                return false;
            if (ram.startup_research_training_steps_==25
                && (!value(ram,0x11e0a,2,1) || !ram.read(0x117c4,1)
                    || ram.bytes_[0x117c4]+count>=39)) return false;
            ram.longword(0x11d54,ram.long_at(0x11d54)-1);
            ram.word_at(0x11d5e,count+1);
            ram.startup_research_training_steps_=1;
        }
        return true;
    }

    // $1cfa0 orders the first project using the selected trained team.
    // Only the observed initial project and an empty bay queue are admitted.
    [[nodiscard]] static bool order_first_production_team(AtariReloadRam& ram) {
        const auto stock=first_production_stock(ram);
        if (!stock || !*stock) return false;
        auto next=ram;
        if (!dispatch_production(next,false,false,true)
            || !value(next,0x11dc6,4,0x00010000)
            || !value(next,0x117c2,1,0x41)
            || !source_hash(next,0x1cfa0,10,"7fd546ee9bbb8fad805730f4238b20089ade112824acbc89d61c47653748de60")
            || !source_hash(next,0x1d142,18,"4224cc527fef326cacfe9bc0b0798d99f3ec8c388e33f4a251b9362d9e1ccfac")
            || !source_hash(next,0x1d20a,0x50,"499be20871d0ea635e66f9dc0af7356e4bd556a984db303295b3926161419dde")
            || !project_order_sound(next)
            || !value(next,0x11e7c,1,2) || !value(next,0x11e7f,1,1)
            || !value(next,0x11ea0,2,0x4040)) return false;
        for (unsigned i=0;i<16;++i)
            next.word_at(0x11d86+2*i,next.word(0x11d86+2*i)-next.word(0x11e80+2*i));
        next.word_at(0x11dc8,0x0102);
        next.word_at(0x11dca,0x4040);
        const std::array<std::uint8_t,1> project{2};
        next.store(0x11d85,project);
        next.word_at(0x1d208,6);
        next.word_at(0x18894,2);
        ram=std::move(next);
        return true;
    }

    // $1d1b2 moves the selected available team to the first free bay.
    // The initial bay and team are the only admitted records here.
    [[nodiscard]] static bool send_first_team_to_bay(AtariReloadRam& ram) {
        auto next=ram;
        if (!dispatch_production(next,false,true)
            || !value(next,0x11d1e,4,0x11dc6) || !value(next,0x11dc6,2,1)
            || !value(next,0x117c2,1,0x41) || !next.read(0x117c3,5)
            || !next.bytes_[0x117c3] || next.bytes_[0x117c3]>=170
            || (!value(next,0x117c8,2,0) && !value(next,0x117c8,2,1))
            || !value(next,0x11d48,1,0)) return false;
        if (!next.read(0x11d2c,4)) {
            if (!source_hash(next,0x11d2c,4,"df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119")
                || !source_hash(next,0x18f12,10,"0a7f06446222a1fefcd1b2e2fcdd0ec8ea31c05cafb41a9e43016366a276dc0b")) return false;
            // $18f12 initializes the bay list pointer on planet entry.
            next.longword(0x11d2c,0x11e0a);
        }
        if (next.long_at(0x11d2c)!=0x11e0a
            || !source_hash(next,0x11e0a,8,"af5570f5a1810b7af78caf4bc70a660f0df51e42baf91d4de5b2328de0e83dfc")
            || !source_hash(next,0x1d1b2,0x56,"90969bfff8044f71904a55fa5b3fdf6e7a1ec20c3f2404e971acde0f646d68c6")
            || !source_hash(next,0x2833e,0x5c,"5db98b2792654c05037547798c5dbb717490beda4b35aa27db092652aa2be937")
            || !source_hash(next,0x1cf54,0x10,"a0d0fa20d94d7f5def281dbe1846d51d718e5e8d0454e87b1e7012fcdca38d14"))
            return false;
        const auto stage=next.bytes_[0x11dc8];
        // A completed order leaves the team available (5). An active
        // order retains status 6 until its progress is packed below.
        if ((stage==0 && !value(next,0x117c5,1,5) && !value(next,0x117c5,1,4)
                && !value(next,0x117c5,1,3))
            || (stage!=0 && !value(next,0x117c5,1,6) && !value(next,0x117c5,1,5)
                && !value(next,0x117c5,1,4))) return false;
        if (stage>=1 && stage<=3 && next.bytes_[0x11dc9]==2) {
            if (!source_hash(next,0x1cf64,0x34,"26c9fcd51965823e63e670e8bf316ec7b1e74bcc000983aacd896893638c1557")
                || !value(next,0x11d1e,4,0x11dc6)
                || (!next.read(0x11dec,1) && !source_hash(next,0x11dec,1,
                    "6e340b9cffb37a989ca544e6bb780a2c78901d3fb33738768511a30617afa01d"))
                || (next.bytes_[0x11dec]&0x0fU)) return false;
            const std::array<std::uint8_t,1> packed{
                static_cast<std::uint8_t>(next.bytes_[0x11dec]|stage)};
            next.store(0x11dec,packed);
            next.word_at(0x11dc8,static_cast<std::uint16_t>(stage<<8U));
            next.word_at(0x1d208,0);
        } else if (next.word(0x11dc8)!=0) return false;
        next.word_at(0x11e0a,1);
        next.word_at(0x11dc6,0);
        const std::array<std::uint8_t,2> assignment{0,3};
        next.store(0x117c8,assignment);
        ram=std::move(next);
        return true;
    }

    // $1d726 selects sound 6 after a successful order. The source's
    // five non-sentinel streams are copied to the sound service buffers.
    [[nodiscard]] static bool project_order_sound(AtariReloadRam& ram) {
        if (!value(ram,0x29f12,4,0x2a866) || !value(ram,0x298a6,1,0)
            || !value(ram,0x29f94,1,0)
            || !source_hash(ram,0x1d726,0x20,"b40c6d8b6ac5635e54627ac99ef63cda1b37df77340163d5552c0c4ad9bb7f26")
            || !source_hash(ram,0x2a8c6,16,"e9ac590875830017af7a0cf1229e8e8fed3346ffd089a0fd4ee90d3276f3f0f9")) return false;
        constexpr unsigned sources[]={0x2a946,0x2af24,0x2af46,0x2af90,0x2afb2};
        constexpr unsigned sizes[]={4,36,132,36,132};
        constexpr const char* hashes[]={
            "612f31cfa7300327d4e18fe1b6f22f10b94829bddd5dc7750fae898af950d60f",
            "675b6102b65b4d275e14ac49d275751b07def5698fa732f011d3b7f7e0d2a6a6",
            "7b5a862060d170f320723d2c5e0bf834fb08b5105b1aa73eb6ead266aeee7fc3",
            "942e109588aeaf863e256c810dd1a9b0201d092d48cbb5638f8e38e71fff5c5a",
            "54c923204f38c53f15f3a104c5605b7b17cd660911ad4aa9993839dfca8e3d45"};
        for (unsigned ch=0;ch<5;++ch) {
            if (!source_hash(ram,sources[ch],sizes[ch],hashes[ch])) return false;
            const auto dest=0x298d2U+ch*0xa0U;
            ram.store(dest,std::span(ram.bytes_).subspan(sources[ch]+2,sizes[ch]-2));
            ram.longword(0x298b2U+ch*4U,dest);
        }
        ram.word_at(0x298a8,0xe0);
        return true;
    }

    [[nodiscard]] static bool dispatch_production(AtariReloadRam& ram,bool training=false,bool send=false,bool order=false,
        bool teams=false,bool bay_return=false) {
        const bool alternate=send || order || teams || bay_return;
        if (ram.callback_pending_ || !value(ram,0x17fce,2,1)
            || !value(ram,0x1a3f6,4,bay_return ? 174 : teams ? 18 : order ? 82 : send ? 173 : training ? 15 : 13)
            || !value(ram,0x1a402,2,bay_return ? 54 : teams ? 17 : order ? 35 : send ? 60 : training ? 15 : 9)
            || !value(ram,0x1a422,1,0) || !value(ram,0x2a498,2,bay_return || send || order ? 3 : 1)
            || !value(ram,0x14396,1,0) || !value(ram,0x298a6,1,0)
            || !value(ram,0x29f12,4,0x2a866) || !value(ram,0x29f94,1,0)
            || !ram.read(0x298a8,2) || !value(ram,0x17fd3,1,1)
            || !ram.read(0x18604,4) || !ram.read(0x183f8,256)) return false;
        auto next=ram;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if (a>next.bytes_.size() || n>next.bytes_.size()-a
                || to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        if (!admit(0x2a49c,0x26,"abebd9243a44801130fe8b40ed906582b9ca1a4033b44a87503b9867cc87629a")
            || !admit(0x29fe2,0x194,"173d8abf63354a5be8d0a0b4f00dc18f22acf5a2b25196d0e34d7e693fdb3740")
            || (!alternate && (!admit(0x2a9a6,16,"92bfa20651e5fde115c3b274b2daee6661f8ea703246899746e54eb679347b77")
                || !admit(0x2b1b2,36,"84c35d16d515e3673a2d06f0ecf35891b941149f308408e6ebeef4e34a767947")))
            || (alternate && (!admit(0x2a9c6,16,"0b36ce3e0d2a6b684e1050978d0699f719d08c3e34fa216bcadfc2f44f14e035")
                || !admit(0x2b1d4,36,"bbc307ee045f32d1ddbc1bfd3af893d603aab28431278561ccd3368d89d6e512")))
            || !admit(0x2b180,52,"359745e6d4a8209cd545e65e328f212a4916248a67c61e5b10cddeb9ca35c5c8")
            || !admit(0x18582,0x18,"689f812e5eff42a18f96c0c14c105e0706386c4e93de1642d940fd8a8451fb36")
            || !admit(0x1a4bc,0x3c,"fcff65ba600707a99009dba6d1e7d3868ce40f332baa550c9cf7f59f82e483da")
            || !admit(0x19438,4,"d6139b082a142ede1a1de0ff9655bd49bbae7fcf8479fe547f96e6126b21a147")
            || (order && (!admit(0x194a0,4,"eea8835a1c3153334fcb2bcba4dd729489ce4f4b0744c0e7a0795a40e100549c")
                || next.long_at(0x194a0)!=0x1cfa0))
            || (!alternate && (!admit(0x1d25c,0x12,"ec412257b542d4f3365250874698a20d41b93127a5b0102ea3e56531b730df09")
                || next.long_at(0x19438)!=0x1d25c))
            || (send && (!admit(0x19504,4,"7c26541d1c91f826fb8f219a97ae1ba1bd0b1b07245221cb95e6fd0bb1be38e6")
                || next.long_at(0x19504)!=0x1d1b2))
            || next.word(alternate ? 0x2a9c6 : 0x2a9a6)!=0xffff
            || next.word(alternate ? 0x2a9d2 : 0x2a9b2)!=(alternate ? 0x96e : 0x94c)
            || next.word(alternate ? 0x2a9d4 : 0x2a9b4)!=0x91a) return false;
        // $29fe2 leaves the first four channels unchanged and copies
        // the two final control streams. It does not synthesize audio here.
        next.word_at(0x298a8,next.word(0x298a8)&0xfbU);
        for (unsigned ch=4;ch<6;++ch) {
            const unsigned source=ch==4 ? (alternate ? 0x2b1d4 : 0x2b1b2) : 0x2b180;
            const unsigned destination=0x298d2U+ch*0xa0U;
            const unsigned size=ch==4 ? 34 : 50;
            next.store(destination,std::span(next.bytes_).subspan(source+2,size));
            next.longword(0x298b2U+ch*4U,destination);
        }
        const auto old=next.long_at(0x18604);
        if (old<0x71100 || old>0x78e00-15*160-16) return false;
        for (unsigned r=0;r<16;++r)
            next.store(old+r*160,std::span(next.bytes_).subspan(0x183f8+r*16,16));
        const std::array<std::uint8_t,2> flags{0,1};
        next.store(0x17fd3,flags);
        next.startup_cursor_projected_=false;
        if (!alternate) next.word_at(0x1d208,0);
        ram=std::move(next);
        return true;
    }

    // $18342 with direction zero leaves the in-range cursor unchanged.
    // The callback returns to the caller at $1a4f8.
    [[nodiscard]] static bool stationary_mouse(AtariReloadRam& ram) {
        if (ram.callback_pending_ || !value(ram,0x17fce,2,1) || !ram.read(0x17fc2,2)
            || !ram.read(0x17fc8,2) || ram.word(0x17fc2)!=74
            || ram.word(0x17fc8)<7 || ram.word(0x17fc8)>191) return false;
        auto next=ram;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if (a>next.bytes_.size() || n>next.bytes_.size()-a
                || to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        if (!admit(0x18342,0x9a,"e6d80b3f87b9af013957c4fee9792983df2641c0c7be958b42e179b6e5cf2aaf")
            || !admit(0x182fe,2,"96a296d224f285c67bee93c30f8a309157f0daa35dc5b87e410b78630a09cfc7")
            || !admit(0x17fc4,4,"707a79c644f654b3f559c09c12b5f1d6b627c40edc538a8c8f84f71067112b63")
            || !admit(0x17fca,4,"fcc5a3242a95cfc719e5277a2c16f61d1b592bc938ab829c6f8b8b8062251744")
            || !admit(0x17fdc,1,"6e340b9cffb37a989ca544e6bb780a2c78901d3fb33738768511a30617afa01d")
            || !admit(0x17fe4,4,"ebcf1446c367781a0b2cf2d62fea693c95bff86f1c866392f6e933f1c5b4f757"))
            return false;
        // The zero direction-table entry and nonzero $17fd0 leave
        // coordinates and the left-button word unchanged.
        if (!value(next,0x17fe4,1,0xff) || !value(next,0x17fe6,2,2)
            || !value(next,0x17fdc,1,0) || !next.read(0x17fd0,2)
            || next.word(0x182fe)!=0 || next.word(0x17fd0)==0
            || next.word(0x17fc6)!=640 || next.word(0x17fcc)!=199) return false;
        ram=std::move(next);
        return true;
    }

    // $1a4f8 evaluates the unchanged position and calls $18bfc. For the
    // observed Earth state, $18c28 writes a name and a city label,
    // then $1a506 waits for release. No simulation step is inferred here.
    [[nodiscard]] static std::optional<std::vector<AtariStartupTextByteWrite>>
    earth_status(AtariReloadRam& ram) {
        if (ram.callback_pending_ || ram.selection_<1 || ram.selection_>3
            || !value(ram,0x13e86,1,1) || !value(ram,0x17fce,2,1)
            || !value(ram,0x17fc2,2,74) || !ram.read(0x17fc8,2)
            || ram.word(0x17fc8)<7 || ram.word(0x17fc8)>191) return std::nullopt;
        auto next=ram;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if (a>next.bytes_.size() || n>next.bytes_.size()-a
                || to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        // The observed initial values are zero. Admit untouched source bytes
        // only when the ownership map has no value for the corresponding word.
        constexpr const char* zero4="df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119";
        constexpr const char* zero2="96a296d224f285c67bee93c30f8a309157f0daa35dc5b87e410b78630a09cfc7";
        // The first status visit starts with an empty descriptor. A later
        // visit retains the descriptor written by this same source routine.
        for (const auto a:{0x13e88U,0x13e8cU,0x11d48U})
            if (!next.read(a,4) && !admit(a,4,zero4)) return std::nullopt;
        const bool empty=value(next,0x13e88,4,0) && value(next,0x13e8c,4,0);
        const bool previous=value(next,0x13e88,4,0x80000000U) && value(next,0x13e8c,4,0xf1);
        if ((!empty && !previous) || !value(next,0x11d48,4,0)) return std::nullopt;
        if ((!next.read(0x11d1a,2) && !admit(0x11d1a,2,zero2))
            || !value(next,0x11d1a,2,0)) return std::nullopt;
        constexpr std::uint32_t status[]={0x150fa,0x151d3,0x151dd};
        constexpr const char* status_hash[]={
            "6cb22947841f7537b41626a25b658edeabe09b6b45f93d979618e26fde0703ca",
            "228a149717d15b9c5268e6e406df40be0b33afd01b110c277605e4012ab73365",
            "5b97db183b2dfa51fcd962bd163999992245cd82fbaa7f94a179042c7f1e8e0b"};
        constexpr const char* compressed_hash[]={
            "8308a5bb1dac3bffdaa5a9e6e016ee3f2d654c7acbdc7c272e8f831dc1f14414",
            "053a6811b92df04a513739c790cc5f966b8df1680d922a55189844981d5a966b",
            "d076d306efad567d0baa0a10255540060de10aca0185aaf40d122e82dd764bf8"};
        constexpr const char* suffix_hash[]={
            "28dbc2bd2883ea22ccc8fddbb1d4bc78f8354230f395c862911eb0fd579b3787",
            "24e081b794a6ad3c5fbdeecce8c8960e2951e70c38e2cf25276099b3fcbfb4ad",
            "73826acaee502a6055e33bf627d8655480852dfe98198bac26328f2afb31eaaf"};
        constexpr std::uint32_t city[]={0x1569f,0x1578e,0x157c5};
        constexpr const char* city_hash[]={
            "3f3679ccda1cc3bf0d12c878aa3493d3b5dffdfe2367b94de8a7b078f404a492",
            "74560f207fddc6711b190181c17a6483147c501dd3fe9ac3c3341ed897018d86",
            "e6133aa193063a86652004819c61e8b99baa8659b9ee36738e23b9ff7c293180"};
        const auto i=next.selection_-1;
        if (!admit(0x18bfc,0xe4,"e12aca96891e0b38379be5d61b52d272b081e6e53f0d6c8e024fc3e4e6575df1")
            || !admit(0x1a4f8,0x20,"8c8fe7c7d0f702620e4ca4440f971795ff9ef1b2a4449dfeafb5700526a460e5")
            || !admit(status[i],0x80,status_hash[i])
            || !admit(0x16a24,0x80,compressed_hash[i])
            || !admit(0x1481b,0x80,suffix_hash[i])
            || !admit(city[i],0x80,city_hash[i])) return std::nullopt;
        next.longword(0x13e88,0x80000000); next.longword(0x13e8c,0xf1);
        std::vector<AtariStartupTextByteWrite> writes;
        for (unsigned step=0;step<4;++step) {
            const auto text=step==1
                ? AtariStartupTextCommandProjection::compressed(next.bytes_,next.owned_,0,next.selection_)
                : AtariStartupTextCommandProjection::string(next.bytes_,next.owned_,
                    step==0 ? 0xac : step==2 ? 2 : 0xf1,next.selection_);
            if (!text) return std::nullopt;
            for (const auto& w:text->writes) {
                next.store(w.address,std::span(&w.value,1));
                writes.push_back(w);
            }
            next.longword(0x178dc,text->cursor); next.longword(0x178e0,text->line_start);
            next.longword(0x178d4,text->foreground); next.longword(0x178d8,text->background);
            const std::array<std::uint8_t,1> zero{0}; next.store(0x178f4,zero);
        }
        ram=std::move(next);
        return writes;
    }

    // $16e78 waits for both buttons. In the observed left-release path
    // $1858e leaves the already drawn cursor in place and $1a55e evaluates
    // the inactive sidebar entry before returning to the foreground loop.
    [[nodiscard]] static bool release_earth_status(AtariReloadRam& ram) {
        if (ram.callback_pending_ || !value(ram,0x17fce,2,1)
            || !value(ram,0x17fc2,2,74) || !value(ram,0x17fc8,2,96)
            || !value(ram,0x17fd3,1,1) || !value(ram,0x17fd4,1,0)
            || !value(ram,0x1a3f6,4,26)) return false;
        auto next=ram;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if (a>next.bytes_.size() || n>next.bytes_.size()-a
                || to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        if (!admit(0x16e78,0xe,"e1fa9f96332437bf74f76f9d28bb740a5509b4f7e44dc6210c181c15c4ba4344")
            || !admit(0x1a51a,0x44,"985ba5880247d943fa02d4d93da147666f53f7347842c22295581ad07033dea8"))
            return false;
        next.word_at(0x17fce,0);
        next.startup_foreground_services_projected_=false;
        next.startup_foreground_idle_poll_projected_=false;
        if (!AtariStartupMapToCursorProjection::project_foreground_idle_services(next)) return false;
        ram=std::move(next);
        return true;
    }

private:
    // $1b452 completes the first local project on the fourth stage.
    // $1cf64 clears the order and $1af84 advances the team status.
    [[nodiscard]] static bool complete_first_production(AtariReloadRam& ram) {
        if ((!value(ram,0x117c5,1,6) && !value(ram,0x117c5,1,5)
                && !value(ram,0x117c5,1,4))
            || !value(ram,0x11d1e,4,0x11dc6)
            || (!ram.read(0x11dec,1) && !source_hash(ram,0x11dec,1,
                "6e340b9cffb37a989ca544e6bb780a2c78901d3fb33738768511a30617afa01d"))
            || !value(ram,0x11dec,1,0) || !value(ram,0x1aea6,2,4)
            || !value(ram,0x1d208,2,6)
            || !source_hash(ram,0x1cf64,0x34,
                "26c9fcd51965823e63e670e8bf316ec7b1e74bcc000983aacd896893638c1557")
            || !source_hash(ram,0x1af84,0x14,
                "ea19f77134f4ac6bd1b789abc8868b503c094afe24e3b3b0280152ac8b6cc04f")
            || !source_hash(ram,0x1d20a,0x50,
                "499be20871d0ea635e66f9dc0af7356e4bd556a984db303295b3926161419dde")
            || !production_completion_sound(ram)) return false;
        ram.word_at(0x11dc8,0);
        const std::array<std::uint8_t,1> zero{0},
            status{static_cast<std::uint8_t>(ram.bytes_[0x117c5]-1)};
        ram.store(0x11dcb,zero);
        ram.store(0x117c5,status);
        ram.word_at(0x18894,0);
        ram.word_at(0x1d208,13);
        return true;
    }

    // $1d20a requests sound 13 through $1d726/$29fe2. Only the
    // observed idle driver and source streams are admitted.
    [[nodiscard]] static bool production_completion_sound(AtariReloadRam& ram) {
        constexpr const char* zero_hash="6e340b9cffb37a989ca544e6bb780a2c78901d3fb33738768511a30617afa01d";
        const auto idle_byte=[&](unsigned address) {
            return (ram.read(address,1) || source_hash(ram,address,1,zero_hash))
                && value(ram,address,1,0);
        };
        if (!value(ram,0x29f12,4,0x2a866) || !idle_byte(0x18b68)
            || !idle_byte(0x298a6) || !idle_byte(0x29f94)
            || !source_hash(ram,0x1d726,0x20,"b40c6d8b6ac5635e54627ac99ef63cda1b37df77340163d5552c0c4ad9bb7f26")
            || !source_hash(ram,0x29fe2,0x194,"173d8abf63354a5be8d0a0b4f00dc18f22acf5a2b25196d0e34d7e693fdb3740")
            || !source_hash(ram,0x2a936,16,"0b9019436ed3e7b1df51bfcea375f079a1ac85adb13bb540c1dbb7ec63d91e5e")
            || !source_hash(ram,0x2a7ea,4,"abd199458a01f7bbaabf0fb9c2f06afdd2fa0e6209d146058bb9086d12b33f06")
            || !source_hash(ram,0x2b862,20,"ee697ef71ab8e2f1609efe6cd26f115820551f2ca6e80f06bceff411272f6e49"))
            return false;
        ram.store(0x29c92,std::span(ram.bytes_).subspan(0x2b864,18));
        ram.longword(0x298ca,0x29c92);
        constexpr unsigned sources[]={0x2ae4e,0x2ae70,0x2ad16,0x2ad16};
        constexpr unsigned sizes[]={36,132,36,36};
        constexpr const char* hashes[]={
            "59e2091a750a165668e0a1ebdfef2ad1aa08b9a860bf744e89bc3ce6314ed8e6",
            "109536386251004a04b09477b25b5e48accf50a41c633a58057528c204878b0d",
            "259f1f2d731733265aa2fde89984f3759133afb3f9de2ebb1f9225c6c676aa25",
            "259f1f2d731733265aa2fde89984f3759133afb3f9de2ebb1f9225c6c676aa25"};
        for (unsigned ch=0;ch<4;++ch) {
            if (0x2a866U+ram.word(0x2a93a+2*ch)!=sources[ch]
                || !source_hash(ram,sources[ch],sizes[ch],hashes[ch])) return false;
            const auto dest=0x298d2U+ch*0xa0U;
            ram.store(dest,std::span(ram.bytes_).subspan(sources[ch]+2,sizes[ch]-2));
            ram.longword(0x298b2U+4*ch,dest);
        }
        const std::array<std::uint8_t,1> zero{0};
        ram.store(0x18b69,zero);
        ram.word_at(0x298a8,0xf0);
        return true;
    }
    [[nodiscard]] static bool draw_training_cursor(AtariReloadRam& ram) {
        if (!ram.read(0x17fc2,2) || !ram.read(0x17fc8,2)) return false;
        AtariStartupCursorState cursor{ram.word(0x17fc2),ram.word(0x17fc8),0x18502,0,1};
        if (!AtariStartupCursorProjection::project(ram,cursor)) return false;
        const std::array<std::uint8_t,2> flags{cursor.drawn,0};
        ram.store(0x17fd3,flags);
        return true;
    }

    static bool source_hash(AtariReloadRam& ram,std::uint32_t a,std::size_t n,const char* hash) {
        if (a>ram.bytes_.size() || n>ram.bytes_.size()-a
            || to_hex(sha256(std::span(ram.bytes_).subspan(a,n)))!=hash) return false;
        std::fill_n(ram.owned_.begin()+a,n,1);
        return true;
    }

    static bool production_training_state(const AtariReloadRam& ram) {
        const auto step=ram.startup_production_training_steps_;
        const auto base=ram.startup_production_training_base_;
        if (!step || step>25 || !base || base>6000 || !ram.read(0x11d54,4)
            || !ram.long_at(0x11d54) || ram.long_at(0x11d54)>=base || !ram.read(0x11d5c,2)
            || (step==25 ? ram.word(0x11d5c)!=0
                : ram.word(0x11d5c)!=base-ram.long_at(0x11d54))
            || !value(ram,0x11d66,2,step==1 || step==25 ? 0 : 25-step)
            || (!value(ram,0x11dc6,2,step==25 || base<6000 ? 1 : 0)
                && !(step==25 && value(ram,0x11dc6,2,0) && value(ram,0x11e0a,2,1)
                    && value(ram,0x117c8,2,3)))) return false;
        return true;
    }

    static bool research_training_state(const AtariReloadRam& ram) {
        const auto step=ram.startup_research_training_steps_;
        if (!step || step>25 || !ram.read(0x11d5e,2) || !ram.read(0x11d54,4)
            || !value(ram,0x11dc6,2,0)
            || !value(ram,0x11d68,2,step==1 || step==25 ? 0 : 25-step)) return false;
        const bool existing=value(ram,0x11e0a,2,1)
            && value(ram,0x117c2,1,1) && value(ram,0x117c5,1,10)
            && value(ram,0x117c8,2,2);
        if (step==25)
            return value(ram,0x11d5e,2,0) && value(ram,0x11e0a,2,1)
                && value(ram,0x117c2,1,1) && value(ram,0x117c8,2,2);
        const auto count=ram.word(0x11d5e);
        const unsigned trained=existing ? ram.bytes_[0x117c4]+1U : 0U;
        return count && count<=40 && ram.long_at(0x11d54)==6000U-count-trained
            && (!ram.read(0x11e0a,2) || !ram.word(0x11e0a) || existing);
    }

    static void normalize_research_record(const AtariReloadRam& ram,std::vector<std::uint8_t>& record) {
        if (!ram.startup_research_training_steps_) return;
        record[0]=0; record[1]=0; record[2]=0x17; record[3]=0x70;
        record[0x0a]=record[0x0b]=record[0x14]=record[0x15]=0;
        record[0xb6]=record[0xb7]=0;
    }

    static bool admit_research_record(AtariReloadRam& ram,const char* hash) {
        if (!research_training_state(ram) || 0x11e54U>ram.bytes_.size()) return false;
        auto record=std::vector<std::uint8_t>(ram.bytes_.begin()+0x11d54,ram.bytes_.begin()+0x11e54);
        normalize_research_record(ram,record);
        if (to_hex(sha256(record))!=hash) return false;
        std::fill_n(ram.owned_.begin()+0x11d54,0x100,1);
        return true;
    }

    // $1b13a services the third queue. The first empty Research slot
    // receives up to forty trainees at the 24th service.
    static bool advance_research_training(AtariReloadRam& ram) {
        if (!research_training_state(ram)) return false;
        const auto step=ram.startup_research_training_steps_;
        const std::array<std::uint8_t,1> status{
            static_cast<std::uint8_t>(step==25 ? 0 : step==24 ? 3 : 1)};
        ram.store(0x1e686,status);
        if (step==25) return true;
        ram.word_at(0x11d68,step==1 ? 23 : step==24 ? 0 : 24-step);
        if (step==24) {
            if (value(ram,0x11e0a,2,1)) {
                if (!source_hash(ram,0x1b13a,0x104,"81ab61c2dd1aa51a236457baedfcc0a07a7b240c24b39e076bd6918abc6942e6")
                    || !value(ram,0x117c2,1,1) || !value(ram,0x117c5,1,10)
                    || !value(ram,0x117c8,2,2) || !ram.read(0x117c4,1)) return false;
                const auto count=ram.word(0x11d5e);
                if (!count || ram.bytes_[0x117c4]+count>39) return false;
                const std::array<std::uint8_t,1> size{
                    static_cast<std::uint8_t>(ram.bytes_[0x117c4]+count)};
                ram.store(0x117c4,size);
                ram.word_at(0x11d5e,0);
                ++ram.startup_research_training_steps_;
                return true;
            }
            if (!source_hash(ram,0x1b13a,0x104,"81ab61c2dd1aa51a236457baedfcc0a07a7b240c24b39e076bd6918abc6942e6")
                || !source_hash(ram,0x1af48,0x18,"81d6944de544ef1bf35036193acd90616f4b0828b0e23ed07bf668e6c2ce21cc")
                || !source_hash(ram,0x1af98,0x60,"dd5db56fc41c5ef360331264a99ded66b54e3cc7f101ad5e3b8528db09226eab")
                || !value(ram,0xb7f7,1,0) || !ram.read(0xb80e,2)
                || ram.word(0xb80e)>=170 || !value(ram,0x11e0a,2,0)) return false;
            const auto team=ram.read(0x117c2,8);
            if (!team || std::any_of(team->begin(),team->end(),[](auto b){return b!=0;})) return false;
            const auto count=ram.word(0x11d5e);
            if (!count || count>40) return false;
            const std::array<std::uint8_t,1> allocated{0x80};
            ram.store(0xb7f7,allocated);
            const auto name=ram.word(0xb80e)+1;
            const auto next_name=static_cast<std::uint16_t>(name>=170 ? 1 : name);
            ram.word_at(0xb80e,next_name);
            const std::array<std::uint8_t,8> record{1,static_cast<std::uint8_t>(next_name),
                static_cast<std::uint8_t>(count-1),10,0,0,0,2};
            ram.store(0x117c2,record);
            ram.word_at(0x11e0a,1);
            ram.word_at(0x11d5e,0);
        }
        ++ram.startup_research_training_steps_;
        return true;
    }

    // $1b0aa counts down the second personnel queue. On its 24th
    // service $1b0c4 allocates the first Production team directly.
    static bool advance_production_training(AtariReloadRam& ram) {
        if (!production_training_state(ram)) return false;
        const auto step=ram.startup_production_training_steps_;
        const std::array<std::uint8_t,1> status{
            static_cast<std::uint8_t>(step==25 ? 0 : step==24 ? 3 : 1)};
        ram.store(0x1e685,status);
        if (step==25) return true;
        ram.word_at(0x11d66,step==1 ? 23 : step==24 ? 0 : 24-step);
        if (step==24) {
            if (ram.startup_production_training_base_<6000) {
                if (!value(ram,0x117c2,1,0x41) || !ram.read(0x117c4,1)
                    || !value(ram,0x28758,2,1) || !value(ram,0x11dc6,2,1)) return false;
                const auto strength=unsigned(ram.bytes_[0x117c4])+ram.word(0x11d5c);
                if (strength>200) return false;
                const std::array<std::uint8_t,1> value_byte{static_cast<std::uint8_t>(strength)};
                ram.store(0x117c4,value_byte);
                ram.word_at(0x11d5c,0);
                ++ram.startup_production_training_steps_;
                return true;
            }
            if (!value(ram,0xb7f7,1,0) || !ram.read(0xb80e,2)
                || ram.word(0xb80e)>=170 || !value(ram,0x28758,2,0)) return false;
            const auto team=ram.read(0x117c2,8);
            if (!team || std::any_of(team->begin(),team->end(),[](auto b){return b!=0;}))
                return false;
            const std::array<std::uint8_t,1> allocated{0x80};
            ram.store(0xb7f7,allocated);
            const auto name=ram.word(0xb80e)+1;
            const auto next_name=static_cast<std::uint16_t>(name>=170 ? 1 : name);
            ram.word_at(0xb80e,next_name);
            const auto count=ram.word(0x11d5c);
            if (!count || count>100 || ram.long_at(0x11d54)!=6000U-count) return false;
            const std::array<std::uint8_t,8> record{0x41,
                static_cast<std::uint8_t>(next_name),static_cast<std::uint8_t>(count-1),6,0,0,0,0};
            ram.store(0x117c2,record);
            ram.word_at(0x28758,1);
            ram.word_at(0x11dc6,1);
            ram.word_at(0x11d5c,0);
        }
        ++ram.startup_production_training_steps_;
        return true;
    }

    static bool value(const AtariReloadRam& ram,std::uint32_t a,unsigned n,std::uint32_t expected) {
        if (!ram.read(a,n)) return false;
        const auto actual=n==1 ? ram.bytes_[a] : n==2 ? ram.word(a) : ram.long_at(a);
        return actual==expected;
    }

    // $2a49c with $2a498=4 requests sound $17. Only the two channel
    // descriptors of its negative header are projected here.
    static bool sound_17(AtariReloadRam& ram) {
        if (!value(ram,0x298a6,1,0)
            || (!value(ram,0x298a8,2,0xf0) && !value(ram,0x298a8,2,0xe0))
            || !value(ram,0x29f12,4,0x2a866) || !value(ram,0x29f94,1,0)) return false;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if (a>ram.bytes_.size() || n>ram.bytes_.size()-a
                || to_hex(sha256(std::span(ram.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(ram.owned_.begin()+a,n,1);
            return true;
        };
        if (!admit(0x2a49c,0x28,"629024781335cfa6d0496d3f65a5b8265921b544beedb79c7e62c5876778f30c")
            || !admit(0x29fe2,0x194,"173d8abf63354a5be8d0a0b4f00dc18f22acf5a2b25196d0e34d7e693fdb3740")
            || !admit(0x2a9d6,16,"4eccf414a4f0ebe4c0dee0d05b2c16ea500551f3165c77c29f8b5a7d668544ea")
            || !admit(0x2b1f6,36,"7a97d61006e4bb2321b62f096ff4f2f9d1920857fc8cbec12c170a3a850d5cac")
            || !admit(0x2b180,36,"afa2bc99a982d7d287ea2538df16ec59a05bc6cad63234778ca5c93464065f31"))
            return false;
        for (unsigned ch=4;ch<6;++ch) {
            const auto source=ch==4 ? 0x2b1f8U : 0x2b182U;
            const auto dest=0x298d2U+ch*0xa0U;
            ram.longword(0x298b2U+ch*4,0);
            ram.store(dest,std::span(ram.bytes_).subspan(source,34));
            ram.longword(0x298b2U+ch*4,dest);
        }
        return true;
    }
};

} // namespace eon
