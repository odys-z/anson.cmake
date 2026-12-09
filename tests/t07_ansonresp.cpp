#include <gtest/gtest.h>
#include <entt/meta/meta.hpp>
#include <entt/meta/factory.hpp>
#include <nlohmann/json.hpp>
#include <iostream>

#include "io/odysz/jprotocol.h"
#include "io/odysz/entt_jserv.h"


using namespace anson;
using namespace std;

static AstMap asts;

static JsonOpt contxt{&asts};

TEST(T07_AnsonRespons, Deserialize) {
    register_jserv(&contxt);
    anlog(to_aststring(asts), PrintFormat{.sep="\n"});

    using Rep = AnsonMsg<AnsonResp>;

    string msgclass = Rep(&contxt).anclass;
    auto mt = entt::resolve(hashed_string{msgclass.c_str()});
    ASSERT_TRUE(mt) << "resolve " << msgclass;

    Rep resp{&contxt};
    std::string json_input = std::format(R"({{"type": "{}", "port": "query", "code": "ok", "body": [{{"m": "Rep 111"}}]}})",
                                         AnsonMsg<AnsonResp>::_type_);

    cout << "[1] " << json_input << endl;
    bool result = Anson::from_json(json_input, resp, &contxt);
    anlog(std::format("[2] ok: {}, anclass: {}, port: {}", result, resp.anclass, resp.port.valof()));

    ASSERT_TRUE(result);
    ASSERT_EQ(AnsonMsg<AnsonResp>::_type_, resp.type);

    EXPECT_EQ("query", resp.port.valof()) << "[3] resp->port.valof()";
    EXPECT_EQ(Port::query, resp.port.url()) << "[3.1] resp->port";
    EXPECT_EQ("query", resp.port) << "[3.2] resp->port";

    AnsonResp repbd = resp.Body();

    cout << "[4] body: " << resp.body_size() << ", type: " << repbd.anclass << endl;
    EXPECT_EQ("ok", AnsonJavaEnumAst::name<MsgCode>(&contxt, resp.code)) << "[4] body[0].code = 'ok'";
    EXPECT_EQ(MsgCode::Code::ok, resp.code) << "[4] body[0].code = ok";

    // issue: there should be an event of on value pasing in the parser.
    string issue = R"({"type": "io.odysz.semantic.jprotocol.AnsonMsg", )"
        R"("code": "ok", "opts": null, "port": "echo", "header": null, )"
        R"("body": [{"type": "io.odysz.semantic.jprotocol.AnsonResp", "rs": null, )"
        R"(parent": "io.odysz.semantic.jprotocol.AnsonMsg", "a": null, "m": "TEST Echo...", )"
        R"("map": {"interfaces": ["/127.0.0.1", "/0:0:0:0:0:0:0:1", "/abcd:0:0:0:abcd:abcd:abcd:abcd%wlan0", "/192.168.0.111"]}, )"
        R"("uri": null}], "addr": null, "version": "1.1", "seq": 0})";

    anwarn("ISSUE: map<string, list<string");
    anwarn(issue);
}

TEST(T07_AnsonResponse, Serialize) {
    register_jserv(&contxt);
    anlog(to_aststring(asts), PrintFormat{.sep="\n"});

    using Req = AnsonMsg<AnsonResp>;
    auto msg = std::make_shared<Req>(Port{&contxt, Port::query});
    AnsonResp bd;
    msg->code = MsgCode::Code::ok;
    bd.m = "TEST AnsonRespse Serialize";
    bd.uri = "AnsonResponse.Serialize";
    msg->Body(bd);
    msg->seq = 0;

    std::ostringstream oss;

    msg->toBlock(oss, contxt);
    std::string json_result = std::move(oss).str();

    std::cout << endl << "Serialized JSON: " << json_result << std::endl;
    ASSERT_EQ((R"({"type": "io.odysz.semantic.jprotocol.AnsonMsg",)"
               R"("body": [{"type": "io.odysz.semantic.jprotocol.AnsonResp",)"
               R"("a": "NA","uri": "AnsonResponse.Serialize","ex": null,"m": "TEST AnsonRespse Serialize",)"
               R"("map": {},"rs": []}],"code": "ok",)"
               R"("header": {"iv64": "","ssToken": "","ssid": "","uid": "","usrAct": []},)"
               R"("port": "query","seq": 0,"version": ""})")
              , json_result) << "serialzied josn string";
}

/**
 * An error reply as java's ServPort.errx() writes it (semantic.jserv 1.6.4), parsed once:
 * the exception is in AnsonResp.ex, besides the message in m. Its subclasses, e.g. DocsException,
 * are tested in anclient.cmake.
 */
TEST(T07_AnsonResp, ReplyEx) {
    AstMap asts;
    JsonOpt opts{&asts};
    register_jserv(&opts);

    string json = R"({"type": "io.odysz.semantic.jprotocol.AnsonMsg", "code": "exSession", "opts": null, "port": "session", "header": null, )"
        R"("body": [{"type": "io.odysz.semantic.jprotocol.AnsonResp", "rs": null, "parent": "io.odysz.semantic.jprotocol.AnsonMsg", "a": null, )"
        R"("ex": {"type": "io.odysz.semantics.x.SemanticException", "excode": 0}
, "m": "Device cpp-test is not registered in domain pm-1.", "map": null, "uri": null}
], "addr": null, "version": "1.1", "seq": 0})";

    AnsonMsg<AnsonResp> reply{&opts};
    ASSERT_TRUE(Anson::from_json(json, reply, &opts));
    ASSERT_EQ(MsgCode::Code::exSession, reply.code);

    AnsonResp& resp = *reply.body[0];
    ASSERT_NE(nullptr, resp.ex);
    ASSERT_EQ(SemanticException::_type_, resp.ex->type);
    ASSERT_EQ(0, resp.ex->excode);
    ASSERT_EQ("Device cpp-test is not registered in domain pm-1.", resp.m);

    // written back: the field is of its declared type, without "type"
    string out = reply.toBlock(opts);
    ASSERT_NE(string::npos, out.find(R"("ex": {"excode": 0})")) << out;

    // a reply without exception
    AnsonMsg<AnsonResp> ok{&opts};
    ASSERT_TRUE(Anson::from_json(R"({"type": "io.odysz.semantic.jprotocol.AnsonMsg", "code": "ok", "port": "session", )"
        R"("body": [{"type": "io.odysz.semantic.jprotocol.AnsonResp", "ex": null, "m": "ok"}]})", ok, &opts));
    ASSERT_EQ(nullptr, ok.body[0]->ex);
}
