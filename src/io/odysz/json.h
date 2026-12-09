/**
 * The eqivalent of gen.antlr.json + JSONAnsonListener
 */
#pragma once

#include <nlohmann/json.hpp>
#include <entt/meta/meta.hpp>
#include <entt/entt.hpp>
#include <entt/meta/container.hpp>
#include <string>
#include <fstream>
#include "semantic/x.h"
#include "anson.h"
#include "jprotocol.h"
#include "anserializer.h"
#include "reflect.h"

namespace anson {
inline static int cnt = 0;
using namespace entt;
using namespace entt::literals;

inline static optional<AnsonAst*> load_ast(JsonOpt* ctx_ptr, string ast_pth) {
    std::ifstream iss(ast_pth);
    if (!iss.is_open()) {
        anerror(string_view(std::format("Can not open the file {}! ", ast_pth)));
        return nullptr;
    }
    AnsonAst *ast = new AnsonAst{};
    EnTTSaxParser handler(*ast, ctx_ptr);

    bool result = nlohmann::json::sax_parse(iss, &handler);

    if (!result) {
        anerror(std::format("AST parsing failed. file{}).", ast_pth));
        return nullptr;
    }
    else if (ctx_ptr->has_ast(ast->dataAnclass)) {
        anwarn(std::format("AST {} already exists. Ingore updating for avoiding unique-ptr deletion error (Only happens with heavy template usage?).",
                           ast->dataAnclass));
        return nullptr;
    }
    else {
        for (auto& [fn, f] : ast->fields)
            if (!LangExt::isblank(f.fieldname) && f.fieldname != fn || LangExt::isblank(f.dataAnclass)) {
                anwarn(std::format("Error fields configuration : {} (fieldname: {}, dataAnclass: {})",
                                   fn, f.fieldname, f.dataAnclass));
                if (LangExt::isblank(f.fieldname))
                    f.fieldname = fn;
            }

        andebug(std::format("AST loaded: {}, field size: {}", ast->dataAnclass, ast->fields.size()));
        ctx_ptr->asts->emplace(ast->dataAnclass, unique_ptr<AnsonAst>(ast));
        return ast;
    }
}

template <typename AN, typename AST>
inline static AST* createAST(AstMap &asts, const string &base_ast_id,
                             map<string, AnsonField> fields) {
    const AN anson{};
    AST *ast = new AST(anson.anclass, false);
    string antype = AN::_type_;
    hashed_string enttype{antype.c_str()};

    ast = new AST(antype);
    ast->baseAnclass = base_ast_id;
    ast->enttypeid = enttype;
    ast->dataAnclass = anson.anclass;

    for (auto& [fn, f] : fields) {
        if (fn != f.fieldname && !LangExt::isblank(f.fieldname))
            anwarn(std::format("Override field {}.{} -> {}", ast->dataAnclass, f.fieldname, fn));
        f.fieldname = string{fn};
    }
    ast->fields = fields;

    string astid = AN().anclass;

    andebug(string_view{std::format("create AST: {}", astid)});

    if (astid == ast->baseAnclass) {
        anerror(std::format("astid.dataAnclass({}) == ast->baseAnclass", ast->dataAnclass));
        throw runtime_error(std::format("astid.dataAnclass({}) == ast->baseAnclass", ast->dataAnclass));
    }

    asts[astid] = unique_ptr<AST>(ast);

    if (!asts.contains(ast->baseAnclass)) {
        anerror(std::format("[!!! Fatal Error !!!] AST {}'s base {} not found. Please register the base first.",
                           ast->dataAnclass, ast->baseAnclass));
    }
    return ast;
}

inline static void register_asts(AstMap &asts) {
    hashed_string enttype;
    string anclass;

    // [abstract class without ctors registered]
    enttype = hashed_string(IJsonable::_anclass_.c_str());
    entt::meta_factory<anson::IJsonable>()
        .type(enttype)
        .data<&anson::IJsonable::anclass>("anclass")
        .data<&anson::IJsonable::type>("type")
        ;

    anclass = IJsonable::_anclass_;
    AnsonAst *ast = new AnsonAst(anclass, false);
    ast->enttypeid = enttype;
    ast->dataAnclass = anclass;
    asts.insert(make_pair(anclass, ast));

    //
    enttype = hashed_string{AnsonField_type.c_str()};
    entt::meta_factory<anson::AnsonField>()
        .type(enttype)
        .data<&anson::AnsonField::fieldname>("fieldname")
        .data<&anson::AnsonField::dataAnclass>("dataAnclass")
        .data<&anson::AnsonField::valType>("valType")
        .data<&anson::AnsonField::isptr>("isptr")
        ;

    ast = new AnsonAst(AnsonField_type);
    ast->base = "";
    ast->enttypeid = enttype;
    ast->dataAnclass = anclass;
    ast->fields = map<string, AnsonField>{
        {"fieldname", {.fieldname="fieldname", .dataAnclass="string"}},
        {"valType", {.fieldname="valType", .dataAnclass="string"}},
        {"dataAnclass", {.fieldname="dataAnclass", .dataAnclass="string"}},
        {"isptr", {.fieldname="isptr", .dataAnclass="string"}}
    };

    asts[AnsonField_type] = unique_ptr<AnsonAst>(ast);

    //
    ast = createAST<Anson, AnsonAst>(asts, IJsonable::_anclass_, map<string, AnsonField>{});

    entt::meta_factory<anson::Anson>()
        .type(ast->enttypeid)
        .base<IJsonable>()
        .ctor<>()
        // .ctor<const std::string&, const std::string>()
        // "type" is registered with IJsonable
        ;

    //
    enttype = hashed_string{Semantics::_type_.c_str()};
    entt::meta_factory<anson::Semantics>()
        .type(enttype)
        .base<Anson>()
        .ctor<>()
        ;

    createAST<Semantics, AnsonAst>(asts, Anson::_type_,
        map<string, AnsonField>{
        });

    //
    enttype = hashed_string{SemanExpr::_type_.c_str()};
    entt::meta_factory<anson::SemanExpr>()
        .type(enttype)
        .base<Anson>()
        .ctor<>()
        .data<&SemanExpr::stype>("stype")
        .data<&SemanExpr::args>("args")
        .data<&SemanExpr::semantics>("semantics")
        .data<&SemanExpr::expect_result>("expect_result");
        ;

    createAST<SemanExpr, AnsonAst>(asts, Semantics::_type_,
        map<string, AnsonField>{
            {"stype", {.dataAnclass="string"}},
            {"args",  {.dataAnclass="list<" + SemanExpr::_type_}},
            {"semantics", {.dataAnclass="list<string"}},
            {"expect_result", {.dataAnclass="string"}}
        });

    //
    enttype = hashed_string{AnCtor::_type_.c_str()};
    entt::meta_factory<anson::AnCtor>()
        .type(enttype)
        .base<Anson>()
        .ctor<>()
        .data<&AnCtor::base>("base")
        .data<&AnCtor::args>("args")
        .data<&AnCtor::body>("body")
        .data<&AnCtor::expect_result>("expect_result")
        ;

    createAST<AnCtor, AnsonAst>(asts, SemanExpr::_type_,
        map<string, AnsonField>{
            {"base", {.dataAnclass=SemanExpr::_type_}},
            {"args",  {.dataAnclass="list<" + SemanExpr::_type_}},
            {"body", {.dataAnclass="list<" + SemanExpr::_type_}},
            {"expect_result", {.dataAnclass="string"}}
        });

    //
    enttype = hashed_string{AnsonAst::_type_.c_str()};
    entt::meta_factory<anson::AnsonAst>()
        .type(enttype)
        .base<Anson>()
        .ctor<>()
        .ctor<std::string, bool>()
        .data<&anson::AnsonAst::isInt>("isInt")
        .data<&anson::AnsonAst::isDouble>("isDouble")
        .data<&anson::AnsonAst::isEnum>("isEnum")
        .data<&anson::AnsonAst::isList>("isList")
        .data<&anson::AnsonAst::isMap>("isMap")
        .data<&anson::AnsonAst::istring>("istring")
        .data<&anson::AnsonAst::isJsonable>("isJsonable")
        .data<&anson::AnsonAst::isPortEnum>("isJavaEnum")
        .data<&anson::AnsonAst::enttypeid>("enttypeid")
        .data<&anson::AnsonAst::dataAnclass>("dataAnclass")
        .data<&anson::AnsonAst::fields>("fields")
        .data<&anson::AnsonAst::enums>("enums")
        .data<&anson::AnsonAst::static_val>("static_val")
        .data<&anson::AnsonAst::baseAnclass>("baseAnclass")
        .data<&anson::AnsonAst::dataAnclass>("dataAnclass")
        .data<&anson::AnsonAst::ctors>("ctors")
        .data<&anson::AnsonAst::ctorsemantics>("ctorsemantics")
        ;

    //
    createAST<AnsonAst, AnsonAst>(asts, Anson::_type_,
        map<string, AnsonField>{
            {"ctors", {.dataAnclass="list<list<list<string"}},
            {"ctorsemantics", {.dataAnclass="list<" + AnCtor::_type_}}
        });

    // ISSUE 2026.6.23 shouldn't type AST = AnsonAst?
    AnsonJavaEnumAst *jeast = createAST<AnsonJavaEnumAst, AnsonJavaEnumAst>(
        asts, AnsonAst::_type_, map<string, AnsonField>{
            {"encode", {.fieldname="encode", .dataAnclass = "map<string, string"}},
            {"decode", {.fieldname="decode", .dataAnclass = "map<string, string"}},
    });

    entt::meta_factory<anson::AnsonJavaEnumAst>()
        .type(jeast->enttypeid)
        .base<AnsonAst>()
        .ctor<string>()
        .data<&anson::AnsonJavaEnumAst::encode>("encode")
        .data<&anson::AnsonJavaEnumAst::decode>("decode")
        ;

    //
    AnsonBodyAst *bdast = createAST<AnsonBodyAst, AnsonBodyAst>(
                            asts, AnsonAst::_type_, map<string, AnsonField>{
        {"A",   {.fieldname="A", .dataAnclass = "map<string, string"}}
    });

    entt::meta_factory<anson::AnsonBodyAst>()
        .type(bdast->enttypeid)
        .base<AnsonAst>()
        .ctor<string>()
        .data<&anson::AnsonBodyAst::uri>("uri"_hs, "uri")
        .data<&anson::AnsonBodyAst::A>("A"_hs, "A")
        ;

    //
    AnsonMsgAst *msgast = createAST<AnsonMsgAst, AnsonMsgAst>(asts, AnsonAst::_type_, map<string, AnsonField>{
        {"bodyAnclass", {.fieldname="bodyAnclass", .dataAnclass = "string"}},
        {"bodyAst", {.fieldname="bodyAst", .dataAnclass = "string"}},
        {"portAnclass", {.fieldname="portAnclass", .dataAnclass = "string"}},
        {"portAst", {.fieldname="portAst", .dataAnclass = "string"}}
    });

    entt::meta_factory<anson::AnsonMsgAst>()
        .type(msgast->enttypeid)
        .base<AnsonAst>()
        .ctor<string>()
        .data<&anson::AnsonMsgAst::bodyAnclass>("bodyAnclass")
        .data<&anson::AnsonMsgAst::bodyAst>("bodyAst")
        .data<&anson::AnsonMsgAst::portAnclass>("portAnclass")
        .data<&anson::AnsonMsgAst::portAst>("portAst")
        ;
}

template<typename T>
inline static void specialize_req(const JsonOpt* ctx, const AnsonBodyAst *body_ast) {
    AnsonMsg<T> msg_req{ctx};
    string anclass = msg_req.anclass;
    hashed_string enttype{anclass.c_str()};

    entt::meta_factory<anson::AnsonMsg<T>>()
        .type(anclass.c_str())
        .template ctor<const JsonOpt*>()
        .template ctor<anson::JavaEnum>() // .template ctor<anson::Port>()
        .template base<anson::Anson>()
        .template data<&anson::AnsonMsg<T>::port>("port")
        .template data<&anson::AnsonMsg<T>::code>("code")
        .template data<&anson::AnsonMsg<T>::version>("version")
        .template data<&anson::AnsonMsg<T>::seq>("seq")
        .template data<&anson::AnsonMsg<T>::header>("header")
        .template data<&anson::AnsonMsg<T>::body>("body")
        ;

    AnsonMsgAst *ast = new AnsonMsgAst(anclass);
    ast->baseAnclass = Anson::_type_;
    ast->enttypeid = enttype;
    ast->dataAnclass = anclass;

    ast->fields = map<string, AnsonField>{
        // {"port", {.fieldname = "port", .dataAnclass=Port::_type_}}, 2026.6.23
        {"port", {.fieldname = "port", .dataAnclass=JavaEnum::_type_}},
        {"code", {.fieldname = "code", .dataAnclass=MsgCode::_type_}},
        {"version", {.fieldname = "version", .dataAnclass="string"}},
        {"seq", {.fieldname = "seq", .dataAnclass="int"}},
        {"header", {.fieldname = "header", .dataAnclass=AnsonHeader::_type_}},
        {"body", {.fieldname = "body", .dataAnclass="list<shared_ptr<"s + T::_type_}}
    };

    ast->get_field_instance = [ast, ctx](const IJsonable& ans, const string& fieldname) -> meta_any {
        auto& concrete = static_cast<const AnsonMsg<T>&>(ans);
        if ("port" == fieldname)
            return entt::forward_as_meta(concrete.port);
        else if ("code" == fieldname)
            return entt::forward_as_meta(concrete.code);
        else if ("version" == fieldname)
            return entt::forward_as_meta(concrete.version);
        else if ("seq" == fieldname)
            return entt::forward_as_meta(concrete.seq);
        else if ("header" == fieldname)
            return entt::forward_as_meta(concrete.header);
        else if ("body" == fieldname)
            return entt::forward_as_meta(concrete.body);

        if (ctx->has_ast(ast->baseAnclass)) {
            AnsonAst *bast = ctx->ast<AnsonAst>(ast->baseAnclass);
            return bast->get_field_instance(ans, fieldname);
        }

        anerror(std::format("get_entt_instance<AnsonMsg{}>(): Failed to get entt field instance: {}",
                            T::_type_, fieldname));
        return {};
    };

    entt::meta_factory<std::vector<std::shared_ptr<T>>>()
        .type(hashed_string{(string("list<shared_ptr<") + T::_type_ + ">>").c_str()})
        ;

    (*ctx->asts)[anclass] = unique_ptr<AnsonMsgAst>(ast);
}

inline static void specialize_respmsg(const JsonOpt* ctx) {
    //
    AnsonBodyAst *ast = createAST<AnsonResp, AnsonBodyAst>(*ctx->asts, AnsonBody::_type_,
        map<string, AnsonField>{
            {"m", {.fieldname="m", .dataAnclass = "string"}},
            {"rs", {.fieldname="rs", .dataAnclass = "list<"s + AnResultset::_type_}},
            {"map", {.fieldname="map", .dataAnclass = "map<string,string"}},
            {"ex",  {.fieldname="ex", .dataAnclass = SemanticException::_type_, .isptr = "true"}}
        });

    entt::meta_factory<anson::AnsonResp>()
        .type(ast->enttypeid)
        .ctor<>()
        .ctor<const std::string&>()
        .base<anson::AnsonBody>()
        .data<&anson::AnsonResp::m>("m")
        .data<&anson::AnsonResp::rs>("rs")
        .data<&anson::AnsonResp::map>("map")
        .data<&anson::AnsonResp::ex>("ex")
        .func<+[](const AnsonResp &inst) -> std::shared_ptr<AnsonResp> {
            andebug(string_view(std::format("{}.func<create_ptr>(const inst)", AnsonResp::_type_)));
            return std::make_shared<AnsonResp>(inst);
        }>("create_ptr")
        ;

    ast->get_field_instance
        = [ast, ctx](const IJsonable& ans, const string& fieldname) -> meta_any {

        if (ast->fields.contains(fieldname)) {
            auto& concrete = static_cast<const AnsonResp&>(ans);
            if ("m" == fieldname)
                return entt::forward_as_meta(concrete.m);
            else if ("rs" == fieldname)
                return entt::forward_as_meta(concrete.rs);
            else if ("map" == fieldname)
                return entt::forward_as_meta(concrete.map);
            else if ("ex" == fieldname)
                return entt::forward_as_meta(concrete.ex);
        }

        if (ctx->has_ast(ast->baseAnclass)) {
            andebug(std::format("------- {} ------- {} ------ {} ",
                                ++cnt, ast->dataAnclass, fieldname));

            AnsonAst *bast = ctx->ast<AnsonAst>(ast->baseAnclass);
            return bast->get_field_instance(ans, fieldname);
        }

        anerror("get_field_instance<AnsonResp>(): Failed to get entt instance (meta_any): "s + fieldname);
        return {};
    };

    specialize_req<AnsonResp>(ctx, ast);
}

inline static void register_msgs(const JsonOpt* ctx) {
    AnsonAst *ast = createAST<SemanticObject, AnsonAst>(*ctx->asts, Anson::_type_,
        map<string, AnsonField>{
            {"data", {.fieldname="data", .dataAnclass = "map<string, string"}}
    });

    entt::meta_factory<anson::SemanticObject>()
        .type(ast->enttypeid)
        .ctor<>()
        .base<anson::Anson>()
        .data<&anson::SemanticObject::data>("data")
        ;

    //
    ast = createAST<AnResultset, AnsonAst>(*ctx->asts, Anson::_type_, map<string, AnsonField>{
        {"columns", {.dataAnclass = "map<string, list<VarType"}},
        {"rows", {.dataAnclass = "list<list<VarType"}}
    });

    ast->get_field_instance
        = [ast, ctx](const IJsonable& ans, const string& fieldname) -> meta_any {

        if (ast->fields.contains(fieldname)) {
            auto& concrete = static_cast<const AnResultset&>(ans);
            if ("columns" == fieldname)
                return entt::forward_as_meta(concrete.colnames);
            else if ("rows" == fieldname)
                return entt::forward_as_meta(concrete.rows);
        }

        if (ctx->has_ast(ast->baseAnclass)) {
            AnsonAst *bast = ctx->ast<AnsonAst>(ast->baseAnclass);
            return bast->get_field_instance(ans, fieldname);
        }

        anerror("get_field_instance<AnResultset>(): Failed to get entt instance (meta_any): "s + fieldname);
        return {};
    };

    entt::meta_factory<anson::AnResultset>()
        .type(ast->enttypeid)
        .ctor<>()
        .base<anson::Anson>()
        .data<&anson::AnResultset::colnames>("columns")
        .data<&anson::AnResultset::rows>("rows")
        ;

    //
    ast = createAST<SessionInf, AnsonAst>(*ctx->asts, Anson::_type_, map<string, AnsonField>{
        {"ssid", {.dataAnclass = "string"}},
        {"uid", {.dataAnclass = "string"}},
        {"roleId", {.dataAnclass = "string"}},
        {"userName", {.dataAnclass = "string"}},
        {"roleName", {.dataAnclass = "string"}},
        {"ssToken", {.dataAnclass = "string"}},
        {"seq", {.dataAnclass = "int"}},
        {"device", {.dataAnclass = "string"}}
    });

    ast->get_field_instance
        = [ast, ctx](const IJsonable& ans, const string& fieldname) -> meta_any {

        if (ast->fields.contains(fieldname)) {
            auto& concrete = static_cast<const SessionInf&>(ans);
            if ("ssid" == fieldname)
                return entt::forward_as_meta(concrete.ssid);
            else if ("uid" == fieldname)
                return entt::forward_as_meta(concrete.uid);
            else if ("roleId" == fieldname)
                return entt::forward_as_meta(concrete.roleId);
            else if ("userName" == fieldname)
                return entt::forward_as_meta(concrete.userName);
            else if ("roleName" == fieldname)
                return entt::forward_as_meta(concrete.roleName);
            else if ("ssToken" == fieldname)
                return entt::forward_as_meta(concrete.ssToken);
            else if ("seq" == fieldname)
                return entt::forward_as_meta(concrete.seq);
            else if ("device" == fieldname)
                return entt::forward_as_meta(concrete.device);
        }

        if (ctx->has_ast(ast->baseAnclass)) {
            AnsonAst *bast = ctx->ast<AnsonAst>(ast->baseAnclass);
            return bast->get_field_instance(ans, fieldname);
        }

        anerror("get_field_instance<SessionInf>(): Failed to get entt instance (meta_any): "s + fieldname);
        return {};
    };

    entt::meta_factory<anson::SessionInf>()
        .type(ast->enttypeid)
        .ctor<>()
        .base<anson::Anson>()
        .data<&anson::SessionInf::ssid>("ssid")
        .data<&anson::SessionInf::uid>("uid")
        .data<&anson::SessionInf::roleId>("roleId")
        .data<&anson::SessionInf::userName>("userName")
        .data<&anson::SessionInf::roleName>("roleName")
        .data<&anson::SessionInf::ssToken>("ssToken")
        .data<&anson::SessionInf::seq>("seq")
        .data<&anson::SessionInf::device>("device")
        ;

    //
    ast = createAST<AnsonHeader, AnsonAst>(*ctx->asts, Anson::_type_,
            map<string, AnsonField>{
              {"uid", {.dataAnclass = "string"}},
              {"ssid",   {.dataAnclass = "string"}},
              {"iv64",   {.dataAnclass = "string"}},
              {"usrAct",   {.dataAnclass = "list<string"}},
              {"ssToken",   {.dataAnclass = "string"}}
            });

    ast->get_field_instance
        = [ast, ctx](const IJsonable& ans, const string& fieldname) -> meta_any {

        if (ast->fields.contains(fieldname)) {
            auto& concrete = static_cast<const AnsonHeader&>(ans);
            if ("uid" == fieldname)
                return entt::forward_as_meta(concrete.uid);
            else if ("ssid" == fieldname)
                return entt::forward_as_meta(concrete.ssid);
            else if ("iv64" == fieldname)
                return entt::forward_as_meta(concrete.iv64);
            else if ("usrAct" == fieldname)
                return entt::forward_as_meta(concrete.usrAct);
            else if ("ssToken" == fieldname)
                return entt::forward_as_meta(concrete.ssToken);
        }

        if (ctx->has_ast(ast->baseAnclass)) {
            AnsonAst *bast = ctx->ast<AnsonAst>(ast->baseAnclass);
            return bast->get_field_instance(ans, fieldname);
        }

        anerror("get_field_instance<AnsonHeader>(): Failed to get entt instance (meta_any): "s + fieldname);
        return {};
    };

    entt::meta_factory<anson::AnsonHeader>()
        .type(ast->enttypeid)
        .base<anson::Anson>()
        .ctor()
        .ctor<const string&, const string&, const string&>()
        .data<&anson::AnsonHeader::uid>("uid")
        .data<&anson::AnsonHeader::ssid>("ssid")
        .data<&anson::AnsonHeader::iv64>("iv64")
        .data<&anson::AnsonHeader::usrAct>("usrAct")
        .data<&anson::AnsonHeader::ssToken>("ssToken")
        ;

    //
    ast = createAST<AnsonBody, AnsonBodyAst>(*ctx->asts, Anson::_type_, map<string, AnsonField>{
        {"uri", {.dataAnclass = "string"}},
        {"a",   {.dataAnclass = "string"}}
    });

    ast->get_field_instance
        = [ast, ctx](const IJsonable& ans, const string& fieldname) -> meta_any {

        if (ast->fields.contains(fieldname)) {
            auto& concrete = static_cast<const AnsonBody&>(ans);
            if ("a" == fieldname)
                return entt::forward_as_meta(concrete.a);
            else if ("uri" == fieldname)
                return entt::forward_as_meta(concrete.uri);
        }

        if (ctx->has_ast(ast->baseAnclass)) {
            AnsonAst *bast = ctx->ast<AnsonAst>(ast->baseAnclass);
            return bast->get_field_instance(ans, fieldname);
        }

        anerror("get_field_instance<AnsonBody>(): Failed to get entt instance (meta_any): "s + fieldname);
        return {};
    };

    entt::meta_factory<anson::AnsonBody>()
        .type(ast->enttypeid)
        .base<anson::Anson>()
        .ctor()
        .ctor<string>()
        .data<&anson::AnsonBody::uri>("uri")
        .data<&anson::AnsonBody::a>("a")
        .data<&anson::AnsonBody::parent>("parent")
        ;

    // SemanticException, an IJsonable as java's since semantic.DA 1.5.33, can be held by shared_ptr<SemanticException>
    ast = createAST<SemanticException, AnsonAst>(*ctx->asts, IJsonable::_anclass_, map<string, AnsonField>{
        {"excode", {.fieldname="excode", .dataAnclass = "int"}}
    });

    ast->get_field_instance
        = [ast, ctx](const IJsonable& ans, const string& fieldname) -> meta_any {
        if ("excode" == fieldname)
            return entt::forward_as_meta(static_cast<const SemanticException&>(ans).excode);

        if (ctx->has_ast(ast->baseAnclass)) {
            AnsonAst *bast = ctx->ast<AnsonAst>(ast->baseAnclass);
            return bast->get_field_instance(ans, fieldname);
        }
        anerror("get_field_instance<SemanticException>(): Failed to get entt instance (meta_any): "s + fieldname);
        return {};
    };

    entt::meta_factory<anson::SemanticException>()
        .type(ast->enttypeid)
        .base<anson::IJsonable>()
        .ctor<>()
        .data<&anson::SemanticException::excode>("excode")
        .func<+[](const SemanticException& inst) { return std::make_shared<SemanticException>(inst); }>("create_ptr")
        ;
    entt::meta_factory<std::shared_ptr<SemanticException>>().template conv<std::shared_ptr<IJsonable>>();
}

template<typename C>
inline static void register_enums(AstMap& asts) {
    string anclass = C::_type_;
    using EType = typename C::Code;

    AnsonJavaEnumAst *ast = new AnsonJavaEnumAst(anclass, true);

    hashed_string enttype{anclass.c_str()};
    ast->enttypeid = enttype;
    ast->dataAnclass = anclass;
    anlog(string_view{std::format("create AST: {}", anclass)});

    ast->get_field_instance = [ast](const IJsonable &j, const string &fieldname) -> meta_any {
        for (size_t ix = 0; ix < C::compter; ix++) {
            if (C::noms[ix] == fieldname) {
                return { static_cast<EType>(ix) };
            }
        }
        return { static_cast<EType>(C::compter) }; // sentinel
    };

    ast->name_of = [ast](const meta_any val_inst) -> string {
        if (auto* val = val_inst.try_cast<EType>()) {
            size_t idx = static_cast<size_t>(*val);
            // TODO 0.1.1 Should return null if idx is a sentinel?
            if (idx < C::compter) {
                return string(C::noms[idx]);
            }
        }
        return "null";
    };

    asts[anclass] = unique_ptr<AnsonJavaEnumAst>(ast);
}

template<typename P>
inline static void register_iport(JsonOpt* ctx, istream& ifstream) {
    AnsonJavaEnumAst *portAst = new AnsonJavaEnumAst{};
    portAst->isPortEnum = true;

    EnTTSaxParser handler(*portAst, ctx);
    bool result = nlohmann::json::sax_parse(ifstream, &handler);
    if (result) {
        string anclass = portAst->dataAnclass;
        hashed_string enttype = hashed_string{anclass.c_str()};

        entt::meta_factory<P>()
            .type(enttype)
            .template base<JavaEnum>()
            .template ctor<const JsonOpt*>()
            .template ctor<const JsonOpt*, std::string>()
            ;

        portAst->enttypeid = enttype;

        (*ctx->asts)[anclass] = unique_ptr<AnsonJavaEnumAst>(portAst);
        ctx->register_polymorph(portAst->baseAnclass, portAst->dataAnclass);
    }
    else
        anerror("Could not setup Port AST!");
}

template<typename P>
inline static void register_iport(JsonOpt* ctx, const string& path) {
    std::ifstream ifstream(path);
    if (!ifstream.is_open()) {
        throw SemanticException(std::format("Could not open the file {}! ", path));
    }
    register_iport<P>(ctx, ifstream);
}
/**
 * @brief register_port
 * Register "io.odysz.semantic.jprotocol.Port"
 *
 * @param asts
 */
inline static void register_port(JsonOpt* ctx) {
    std::istringstream ifstream(
    R"({   "type": "io.odysz.reflect.AnsonJavaEnumAst", "baseAnclass": "io.odysz.anson.JavaEnum",
    "dataAnclass": "io.odysz.semantic.jprotocol.Port",
    "encode" : { "ping": "ping.ws", "heartbeat": "ping.serv", "session": "login.serv", "query": "r.serv", "update": "u.serv", "insert": "c.serv", "del": "d.serv", "echo": "echo.less",
      "file": "file.serv", "userstier": "users.tier", "stree": "s-tree.serv", "dataset": "ds.serv", "datasetier": "ds.tier", "docstier": "docs.tier", "syntier": "sync.tier" },
    "decode" : { "ping.ws": "ping", "ping.serv": "heartbeat", "login.serv": "session", "r.serv": "query", "u.serv": "update", "c.serv": "insert", "d.serv": "del", "echo.less": "echo",
      "file.serv": "file", "users.tier": "userstier", "s-tree.serv": "stree", "ds.serv": "dataset", "ds.tier": "datasetier", "docs.tier": "docstier", "sync.tier": "syntier" } })"
    );

    register_iport<Port>(ctx, ifstream);
}

inline static void register_varctors() {
    function<meta_any()> *f;

    f = new function<meta_any()> {[]()->meta_any{ return meta_any{vector<string>{}}; }};
    LangExt::register_ctor("list<string", f);
    f = new function<meta_any()> {[]()->meta_any{ return meta_any{vector<vector<string>>{}}; }};
    LangExt::register_ctor("list<list<string", f);

    f = new function<meta_any()> {[]()->meta_any{ return meta_any{vector<LangExt::VarType>{}}; }};
    LangExt::register_ctor("list<VarType", f);
    LangExt::register_ctor("list<LangExt::VarType", f);

    f = new function<meta_any()> {[]()->meta_any{ return meta_any{vector<vector<LangExt::VarType>>{}}; }};
    LangExt::register_ctor("list<list<VarType", f);
    LangExt::register_ctor("list<list<LangExt::VarType", f);
}

/**
 * Registers the conversion shared_ptr<D> -> shared_ptr<B>, so that a slot declared as shared_ptr<B>,
 * a field, a list element, or a map value, can hold a D deserialized from its "type".
 * D must also have a function "create_ptr" registered, returning a shared_ptr<D>.
 *
 * E.g. register_ptr_conv<DocProfile, JProfile>() for a field shared_ptr<JProfile> profile.
 */
template<typename D, typename B>
inline static void register_ptr_conv() {
    entt::meta_factory<std::shared_ptr<D>>().template conv<std::shared_ptr<B>>();
}

// inline static function<shared_ptr<Anson>(const Anson&)> create_ptr = [](const Anson & inst) {
//     return make_shared<Anson>(inst);
// };

template <typename BD, typename BD_Base>
inline static void body_specialize_msg(const JsonOpt* ctx, AnsonBodyAst* bodyAst,
                   const std::function<void(meta_factory<BD>&, AnsonBodyAst *ast)>& registerBodyFields) {
    int l = bodyAst->fields.size();
    for (auto& [fn, f] : bodyAst->fields) {
        if (f.fieldname != fn || LangExt::isblank(f.dataAnclass)) {
            if (!LangExt::isblank(f.fieldname))
                anwarn(std::format("Error fields configuration : {} (fieldname: {}, dataAnclass: {})",
                               fn, f.dataAnclass, f.fieldname));
            f.fieldname = fn;
        }
    }

    string anclass = bodyAst->dataAnclass;
    hashed_string enttype = hashed_string{anclass.c_str()};

    meta_factory<BD> protype =
        entt::meta_factory<BD>()
            .type(enttype)
            .template base<BD_Base>()
            .template ctor<>()
            .template func<+[](const BD &inst) -> std::shared_ptr<BD> {
                andebug(std::format("{}.func<create_ptr>(const inst)", inst.anclass));
                return std::make_shared<BD>(inst);
            }>("create_ptr")
        ;

    bodyAst->enttypeid = enttype;
    registerBodyFields(protype, bodyAst);

    if (!ctx->has_ast(anclass))
        (*ctx->asts)[anclass] = unique_ptr<AnsonBodyAst>(bodyAst);

    specialize_req<BD>(ctx, bodyAst);
}

template <typename Rq, typename RqBase>
inline static bool load_msg_specialAst(const JsonOpt* ctx, std::istream &iss,
                   const std::function<void(meta_factory<Rq>&, AnsonBodyAst *ast)>& registerBodyFields) {
    AnsonBodyAst *bodyAst = new AnsonBodyAst{};
    EnTTSaxParser handler(*bodyAst, ctx);

    bool result = nlohmann::json::sax_parse(iss, &handler);
    if (result) {
        body_specialize_msg<Rq, RqBase>(ctx, bodyAst, registerBodyFields);
    }
    return result;
}

template <typename Rq, typename RqBase>
inline static bool setup_msg_specialAst(const JsonOpt* ctx, const string &ast_json,
                   const std::function<void(meta_factory<Rq>&, AnsonBodyAst *ast)> registerBodyFields) {
    std::istringstream iss(ast_json);
    return load_msg_specialAst<Rq, RqBase>(ctx, iss, registerBodyFields);
}

template <typename Rq, typename RqBase>
inline static void specialize_msg_astpth(const JsonOpt* ctx, const string &ast_pth,
                   const std::function<void(meta_factory<Rq>&, AnsonBodyAst *ast)> & registerBodyFields) {
    std::ifstream ifstream(ast_pth);
    if (!ifstream.is_open()) {
        anerror(string_view(std::format("Could not open the file {}! ", ast_pth)));
        throw SemanticException(std::format("Can not open the file {}! ", ast_pth));
    }
    else if (!load_msg_specialAst<Rq, RqBase>(ctx, ifstream, registerBodyFields)) {
        anerror(string_view(std::format("Could not load AST from {}!\nAbsolute Path: {}, exists: {}",
                                        ast_pth,
                                        Utils::safeAbsolute({ast_pth}).string(),
                                        filesystem::exists(ast_pth))));

        throw SemanticException(std::format("Can not load AST from {}! ", ast_pth));
    }
}

}

