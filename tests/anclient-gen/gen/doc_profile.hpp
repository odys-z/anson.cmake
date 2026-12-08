#pragma once

#include <entt/meta/factory.hpp>
#include <entt/meta/meta.hpp>

#include <io/odysz/anson.h>
#include <io/odysz/jprotocol.h>
#include <io/odysz/entt_jserv.h>
#include <io/odysz/module/rs.h>

#include <io/odysz/gen/semantier.hpp>
#include <io/odysz/gen/doctier.hpp>


namespace anson {

class DocProfile : public anson::JProfile {
public:
    inline static const std::string _type_ = "io.odysz.semantic.tier.docs.DocProfile";
    string domain;
    string synode;
    Device device;
    string webroot;
    string servroot;

    DocProfile() : JProfile() {
        Type(_type_);
    }
};

inline static void register_docprofileAst(JsonOpt* ctx) {

    AnsonAst * ast = createAST <DocProfile, AnsonAst> (
        *ctx->asts, JProfile::_type_, map <string, AnsonField> {
        {"domain", {.dataAnclass="string"} },
        {"synode", {.dataAnclass="string"} },
        {"device", {.dataAnclass="io.odysz.semantic.tier.docs.Device"} },
        {"webroot", {.dataAnclass="string"} },
        {"servroot", {.dataAnclass="string"} },
       });

    entt::meta_factory <anson::DocProfile> ()
        .type(ast->enttypeid)
        .base<JProfile>()

        .data<&anson::DocProfile::domain>("domain")
        .data<&anson::DocProfile::synode>("synode")
        .data<&anson::DocProfile::device>("device")
        .data<&anson::DocProfile::webroot>("webroot")
        .data<&anson::DocProfile::servroot>("servroot")
        ;

        //
        ast->get_field_instance = [ast, ctx](const IJsonable& ans, const string& fieldname) -> meta_any {
            if (ast->fields.contains(fieldname)) {
                auto& concrete = static_cast<const DocProfile&>(ans);
                if ("domain" == fieldname)
                    return entt::forward_as_meta(concrete.domain);
                if ("synode" == fieldname)
                    return entt::forward_as_meta(concrete.synode);
                if ("device" == fieldname)
                    return entt::forward_as_meta(concrete.device);
                if ("webroot" == fieldname)
                    return entt::forward_as_meta(concrete.webroot);
                if ("servroot" == fieldname)
                    return entt::forward_as_meta(concrete.servroot);
            }

            if (ctx->has_ast(ast->baseAnclass)) {
                AnsonAst *bast = ctx->ast<AnsonAst>(ast->baseAnclass);
                return bast->get_field_instance(ans, fieldname);
            }

            anerror("get_field_instance<DocProfile>(): Failed to get entt instance (meta_any)");
            return { };
        };
}

}
