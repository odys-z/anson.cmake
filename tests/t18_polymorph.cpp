/**
 * Polymorphism: a slot declared as shared_ptr<JProfile> holding a DocProfile, by the json's "type".
 *
 * - Deserializing: an object is of the type named by its leading "type", if that is a subclass of the
 *   declared type and the slot is a shared_ptr (a field, a list element, or a map value);
 *   otherwise of the declared type. A field held by value is always of its declared type.
 * - Serializing: the root and the elements of lists and maps are written with "type";
 *   a field's value only if it is not of the field's declared type.
 */
#include <gtest/gtest.h>
#include <entt/meta/meta.hpp>
#include <entt/meta/factory.hpp>

#include "io/odysz/entt_jserv.h"
#include <gen/doc_profile.hpp>

namespace anson {

using namespace std;

/** Hand written for the test; the generator doesn't produce shared_ptr fields yet. */
class PolyHolder : public Anson {
public:
    inline static const std::string _type_ = "io.odysz.anson.t18.PolyHolder";
    shared_ptr<JProfile> profile;           // can be a DocProfile
    JProfile byval;                         // always a JProfile
    vector<shared_ptr<JProfile>> profiles;  // elements can be DocProfiles
    map<string, shared_ptr<JProfile>> pmap; // values can be DocProfiles

    PolyHolder() : Anson() {
        Type(_type_);
    }
};

inline static void register_polyholderAst(JsonOpt* ctx) {
    AnsonAst * ast = createAST <PolyHolder, AnsonAst> (
        *ctx->asts, Anson::_type_, map <string, AnsonField> {
        {"profile", {.dataAnclass=JProfile::_type_, .isptr="true"} },
        {"byval", {.dataAnclass=JProfile::_type_} },
        {"profiles", {.dataAnclass="list<shared_ptr<"s + JProfile::_type_} },
        {"pmap", {.dataAnclass="map<string, shared_ptr<"s + JProfile::_type_} },
       });

    entt::meta_factory <anson::PolyHolder> ()
        .type(ast->enttypeid)
        .base<Anson>()
        .data<&anson::PolyHolder::profile>("profile")
        .data<&anson::PolyHolder::byval>("byval")
        .data<&anson::PolyHolder::profiles>("profiles")
        .data<&anson::PolyHolder::pmap>("pmap")
        ;

    ast->get_field_instance = [ast, ctx](const IJsonable& ans, const string& fieldname) -> meta_any {
        if (ast->fields.contains(fieldname)) {
            auto& concrete = static_cast<const PolyHolder&>(ans);
            if ("profile" == fieldname)
                return entt::forward_as_meta(concrete.profile);
            if ("byval" == fieldname)
                return entt::forward_as_meta(concrete.byval);
            if ("profiles" == fieldname)
                return entt::forward_as_meta(concrete.profiles);
            if ("pmap" == fieldname)
                return entt::forward_as_meta(concrete.pmap);
        }
        if (ctx->has_ast(ast->baseAnclass)) {
            AnsonAst *bast = ctx->ast<AnsonAst>(ast->baseAnclass);
            return bast->get_field_instance(ans, fieldname);
        }
        anerror("get_field_instance<PolyHolder>(): Failed to get entt instance (meta_any)");
        return { };
    };
}

namespace {

void register_t18(AstMap& asts, JsonOpt& contxt) {
    register_asts(asts);
    register_jprofileAst(&contxt);
    register_deviceAst(&contxt);
    register_docprofileAst(&contxt);
    register_polyholderAst(&contxt);

    // what a slot shared_ptr<JProfile> needs to hold a JProfile or a DocProfile
    entt::meta_factory<JProfile>()
        .func<+[](const JProfile& inst) { return std::make_shared<JProfile>(inst); }>("create_ptr");
    entt::meta_factory<DocProfile>()
        .func<+[](const DocProfile& inst) { return std::make_shared<DocProfile>(inst); }>("create_ptr");
    register_ptr_conv<DocProfile, JProfile>();
}

const string poly_json =
    R"({"type": "io.odysz.anson.t18.PolyHolder",)"
    R"("profile": {"type": "io.odysz.semantic.tier.docs.DocProfile", "home": "h0", "domain": "zsu",)"
    R"(            "device": {"id": "X0001"}},)"
    R"("byval": {"type": "io.odysz.semantic.tier.docs.DocProfile", "home": "h1", "domain": "dropped"},)"
    R"("profiles": [{"type": "io.odysz.semantic.jsession.JProfile", "home": "l0"},)"
    R"(             {"type": "io.odysz.semantic.tier.docs.DocProfile", "home": "l1", "domain": "ura"}],)"
    R"("pmap": {"a": {"type": "io.odysz.semantic.tier.docs.DocProfile", "home": "m0", "domain": "zsu"},)"
    R"(         "b": {"home": "m1"}}})";

/** Checks a PolyHolder parsed from poly_json, or written and read back. */
void assert_t18(const PolyHolder& h) {
    // shared_ptr field: a DocProfile, with its own fields
    ASSERT_TRUE(h.profile);
    auto dp = dynamic_pointer_cast<DocProfile>(h.profile);
    ASSERT_TRUE(dp) << "profile is not a DocProfile";
    ASSERT_EQ("h0", dp->home);
    ASSERT_EQ("zsu", dp->domain);
    ASSERT_EQ("X0001", dp->device.id);

    // by value: a JProfile, the subclass's fields dropped
    ASSERT_EQ(JProfile::_type_, h.byval.anclass);
    ASSERT_EQ("h1", h.byval.home);

    // list elements
    ASSERT_EQ(2, h.profiles.size());
    ASSERT_FALSE(dynamic_pointer_cast<DocProfile>(h.profiles[0]));
    ASSERT_EQ("l0", h.profiles[0]->home);
    auto l1 = dynamic_pointer_cast<DocProfile>(h.profiles[1]);
    ASSERT_TRUE(l1) << "profiles[1] is not a DocProfile";
    ASSERT_EQ("l1", l1->home);
    ASSERT_EQ("ura", l1->domain);

    // map values; "b" has no "type": the declared type
    ASSERT_EQ(2, h.pmap.size());
    auto ma = dynamic_pointer_cast<DocProfile>(h.pmap.at("a"));
    ASSERT_TRUE(ma) << "pmap[a] is not a DocProfile";
    ASSERT_EQ("m0", ma->home);
    ASSERT_EQ("zsu", ma->domain);
    ASSERT_FALSE(dynamic_pointer_cast<DocProfile>(h.pmap.at("b")));
    ASSERT_EQ(JProfile::_type_, h.pmap.at("b")->anclass);
    ASSERT_EQ("m1", h.pmap.at("b")->home);
}

} // namespace

/** json -> PolyHolder */
TEST(T18_Polymorph, Deserialize) {
    AstMap asts;
    JsonOpt contxt{&asts};
    register_t18(asts, contxt);

    PolyHolder h;
    ASSERT_TRUE(Anson::from_json(poly_json, h, &contxt));
    assert_t18(h);
}

/** A "type" which is not a subclass of the declared type: the declared type. {}: the declared type. */
TEST(T18_Polymorph, NotSubclass_Empty) {
    AstMap asts;
    JsonOpt contxt{&asts};
    register_t18(asts, contxt);

    PolyHolder h;
    ASSERT_TRUE(Anson::from_json(
        R"({"type": "io.odysz.anson.t18.PolyHolder",)"
        R"("profile": {"type": "io.odysz.semantic.tier.docs.Device", "home": "h0"},)"
        R"("pmap": {"e": {}}})", h, &contxt));

    ASSERT_TRUE(h.profile);
    ASSERT_EQ(JProfile::_type_, h.profile->anclass);
    ASSERT_EQ("h0", h.profile->home);

    ASSERT_TRUE(h.pmap.at("e"));
    ASSERT_EQ(JProfile::_type_, h.pmap.at("e")->anclass);
}

/** PolyHolder -> json -> PolyHolder */
TEST(T18_Polymorph, Serialize) {
    AstMap asts;
    JsonOpt contxt{&asts};
    register_t18(asts, contxt);

    PolyHolder h;
    auto dp = make_shared<DocProfile>();
    dp->home = "h0"; dp->domain = "zsu"; dp->device.id = "X0001";
    h.profile = dp;
    h.byval.home = "h1";

    auto l0 = make_shared<JProfile>(); l0->home = "l0";
    auto l1 = make_shared<DocProfile>(); l1->home = "l1"; l1->domain = "ura";
    h.profiles = {l0, l1};

    auto m0 = make_shared<DocProfile>(); m0->home = "m0"; m0->domain = "zsu";
    auto m1 = make_shared<JProfile>(); m1->home = "m1";
    h.pmap = {{"a", m0}, {"b", m1}};

    string json = h.toBlock(contxt);
    aninfo(json);

    // root: with "type"
    ASSERT_TRUE(json.starts_with(R"({"type": "io.odysz.anson.t18.PolyHolder")"));
    // a field of a subclass: with "type"
    ASSERT_NE(string::npos, json.find(R"("profile": {"type": "io.odysz.semantic.tier.docs.DocProfile")"));
    // a field of its declared type: without
    ASSERT_NE(string::npos, json.find(R"("byval": {"customExt")"));
    ASSERT_NE(string::npos, json.find(R"("device": {"devname")"));
    // list elements and map values: always with "type"
    ASSERT_NE(string::npos, json.find(R"("profiles": [{"type": "io.odysz.semantic.jsession.JProfile")"));
    ASSERT_NE(string::npos, json.find(R"("b": {"type": "io.odysz.semantic.jsession.JProfile")"));

    PolyHolder h2;
    ASSERT_TRUE(Anson::from_json(json, h2, &contxt));

    ASSERT_TRUE(dynamic_pointer_cast<DocProfile>(h2.profile));
    ASSERT_EQ("X0001", dynamic_pointer_cast<DocProfile>(h2.profile)->device.id);
    ASSERT_EQ("h1", h2.byval.home);
    ASSERT_EQ(2, h2.profiles.size());
    ASSERT_TRUE(dynamic_pointer_cast<DocProfile>(h2.profiles[1]));
    ASSERT_TRUE(dynamic_pointer_cast<DocProfile>(h2.pmap.at("a")));
    ASSERT_FALSE(dynamic_pointer_cast<DocProfile>(h2.pmap.at("b")));
}

/** A null shared_ptr field: null, and back. */
TEST(T18_Polymorph, NullPtr) {
    AstMap asts;
    JsonOpt contxt{&asts};
    register_t18(asts, contxt);

    PolyHolder h;
    string json = h.toBlock(contxt);
    ASSERT_NE(string::npos, json.find(R"("profile": null)")) << json;

    PolyHolder h2;
    ASSERT_TRUE(Anson::from_json(json, h2, &contxt));
    ASSERT_FALSE(h2.profile);
}

}

namespace anson {

/**
 * SemanticException is a TransException implementing IJsonable, as java's since semantic.DA 1.5.33:
 * only excode is written. Its subclass DocsException, held by a shared_ptr<SemanticException>,
 * is tested in Anclient.cmake.
 */
TEST(T18_Polymorph, SemanticException) {
    AstMap asts;
    JsonOpt contxt{&asts};
    register_t18(asts, contxt);
    register_msgs(&contxt);

    static_assert(std::is_base_of_v<IJsonable, SemanticException>);
    static_assert(std::is_base_of_v<TransException, SemanticException>);
    static_assert(!std::is_base_of_v<Anson, SemanticException>);

    SemanticException x("semantics error");
    x.excode = 91;
    ASSERT_EQ("semantics error", string(x.what()));

    string json = x.toBlock(contxt);
    ASSERT_EQ(R"({"type": "io.odysz.semantics.x.SemanticException","excode": 91})", json);

    // through the interface, as java's IJsonable.toBlock()
    const IJsonable& j = x;
    ASSERT_EQ(json, j.toBlock(contxt));

    SemanticException y;
    ASSERT_EQ("", string(y.what()));
    ASSERT_TRUE(IJsonable::from_json(json, y, &contxt));
    ASSERT_EQ(91, y.excode);
    ASSERT_EQ(SemanticException::_type_, y.type);
    ASSERT_EQ(SemanticException::_type_, y.anclass);

    // still thrown and caught as before
    try {
        throw SemanticException("Can not open the file {}!", "x.json");
    } catch (const TransException& e) {
        ASSERT_EQ("Can not open the file x.json!", string(e.what()));
    }
}

}
