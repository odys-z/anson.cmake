#pragma once

#include <entt/meta/factory.hpp>
#include <entt/meta/meta.hpp>

#include "common.h"
#include "reflect.h"
#include "module/rs.h"
#include "semantic/x.h"

namespace anson {

/**
 * @brief The AnsonBody class
 * java type: io.odysz.semantic.jprotocol
 */
class AnsonBody : public anson::Anson {
public:
    inline static const string _type_ = "io.odysz.semantic.jprotocol.AnsonBody";

    string a;
    string uri;

    /**
     * Java: @AnsonField(ref=AnsonField.enclosing) AnsonMsg parent, serialized by java as the
     * envelope's class name. Kept here only to accept that value when deserializing; it is
     * registered in entt meta but not in the AST fields, so it is never serialized from c++.
     * TODO: replace with generated ignoreFrom/ignoreTo support for all language peers.
     */
    string parent;

    AnsonBody() : Anson(_type_) {}
    AnsonBody(string a) : Anson(_type_), a(a) {}
};

class AnsonHeader : public anson::Anson {
public:
    inline static const string _type_ = "io.odysz.semantic.jprotocol.AnsonHeader";

    string uid;
    string ssid;
    string iv64;
    vector<string> usrAct;

    /**
     * Session token, encrypt(key=session-token, text=ssid+uid, iv) : iv
     * in base64, where session-token is reply of login.
     *
     * @since java 1.4.36, cmake 0.1
     */
    string ssToken;

    AnsonHeader() : Anson(_type_) {}

    AnsonHeader(const string& uid, const string &ssid, const string &ssToken)
        : Anson(_type_), uid(uid), ssid(ssid), ssToken(ssToken) {}

    AnsonHeader & Act(const string &funcId, const string &cmd, const string &cate, const string &remarks = "") {
        usrAct = {funcId, cmd, cate, remarks};
        return *this;
    }

    AnsonHeader & Act(const vector<string> &act) {
        usrAct = act;
        return *this;
    }
};

struct CRUD {
    inline static const string C = "I";
    inline static const string R = "R";
    inline static const string U = "U";
    inline static const string D = "D";
};

class UserReq : public AnsonBody {
public:
    inline static const string _type_ = "io.odysz.semantic.jprotocol.UserReq";
    // map<string, entt::any> data;
    map<string, LangExt::VarType> data;

    UserReq(string a) : AnsonBody(a) { Type(_type_); }
    UserReq() : UserReq("null") {}
};

/**
 * (In cpp, Port cannot be a enum type)
 */
class Port : public JavaEnum {
public:
    inline static const std::string _type_ = "io.odysz.semantic.jprotocol.Port";

    inline static const std::string ping = "ping.ws";
    inline static const std::string heartbeat = "ping.serv";
    inline static const std::string session = "login.serv";

    inline static const std::string query = "r.serv";
    inline static const std::string update = "u.serv";
    inline static const std::string insert = "c.serv";
    inline static const std::string del = "d.serv";
    inline static const std::string echo = "echo.less";
    inline static const std::string file = "file.serv";
    /** document manager's semantic tier ("docs.tier") */
    inline static const std::string docstier = "docs.tier";

    /**
     * FIXME
     * A temperary port for avoiding new IPort type in *.cmake.
     * Must be moved to SynDocollPort in Anclient.cmake 0.1.1.
    inline static const std::string docoll = "docoll.syn";
     */

    /** Not entt registered */
    Port(const AnsonJavaEnumAst* ast): JavaEnum(ast, _type_, "na") {
        andebug("Port Default Cosntructor");
    }

    /** Not entt registered */
    Port(const AnsonJavaEnumAst* ast, string enum_val) : JavaEnum(ast, _type_, enum_val) {
        andebug("Port Cosntructor<string>("s + enum_val + ").enm = " + enm);
    }

    Port(const JsonOpt* ctx, string enumval)
        : JavaEnum(ctx == nullptr ? nullptr : ctx->ast<AnsonJavaEnumAst>(_type_), _type_, enumval) { }

    /**
     * @brief Port
     *
     * @param ctx The bridge / context of c++ to Json.
     * A nullptr is tolerated but is senseless if creating a JavaEnum without intending to serialize.
     */
    Port(const JsonOpt* ctx): Port(ctx, "na") { }
};

/**
 * @brief The JProtocol class
 * Design Notes: Debunking the myth of understanding Port & protocol root.

 * With the introducing multiple jprotocol sets concept, it's clear that Anson (de)serializing
 * for AnsonMsg is based upon the registered Asts, and port / java enum factories. This should
 * wrap up into a protocol set, as the semantics explain, i. e. deserialize AnsonMsg<?>. So, now
 * a JProtocol instance, together with the registered ASTs, should now be the context of explain /
 * deserialize AnsonMsg<?>.

 * This also explains why the hard to find the correct type to place the IPort factory.

 * Tasks
 * =====

 * A - keep synode jserv stable for publish the desktop application
 * ----------------------------------------------------------------
 * 1. Extend Anson.cmake, to have it using different context while (de)serializing
 * 2. Extend Anclient.cmake, to have it manage JProtocol instances for communicate with different services.
 * 3. Implement Doclientier and RegistClient in the same Slint App singleton.

 * To be verified: this compitable to the semantic-jserv (syonde tier) as the server doesn't care multple protocol sets.

 * B - upgrade synode to include a separated network layer
 * -------------------------------------------------------

 * 4. Upgrade Anson.java, to have it using different context while (de)serializing
 * 5. Update semantic-jserv, to have it manage JProtocol instances for communicate with different services.
 * 6. Refactor Anclient.android and the SynssionTier.
 */
class JProtocol {
public:
    const JsonOpt* ctx = nullptr;
    string protocolpath;

    JProtocol(const string& protocolpath, const JsonOpt* ctx) : protocolpath(protocolpath), ctx(ctx) { }
};

// MsgCode
template <typename E, size_t N>
struct EnEnregistrement {
    using Code = E;
    Code valeur;
    static inline const string _type_;
    static inline constexpr size_t compter = N;
    static inline const std::array<std::string_view, N> noms;

    EnEnregistrement(E v) : valeur(v) {
        andebug("EnEnregistrement Constructeur: "s + _type_);
    }

    static std::string to_string(E v) {
        return std::string(noms[static_cast<size_t>(v)]);
    }

    constexpr bool operator==(std::string_view s) const {
        for (int i = 0; i < compter; i++) {
            if (noms[i] == s) return true;
        }
        return false;
    }

    constexpr bool operator==(E v) const {
        return valeur == v;
    }
};

enum class MsgCodeEnum { ok, exSession, exSemantic, exIo, exTransct, exDA, exGeneral, ext, _sentinel_ };
using MsgCode = EnEnregistrement<MsgCodeEnum, static_cast<size_t>(MsgCodeEnum::_sentinel_) + 1>;
template<> const string MsgCode::_type_ = "io.odysz.semantic.jprotocol.MsgCode";

template<> constexpr std::array<std::string_view, 9> MsgCode::noms = {
    "ok", "exSession", "exSemantic", "exIo", "exTransct", "exDA", "exGeneral", "ext", "_sentinel_"
};

class AnsonResp : public AnsonBody {
public:
    inline static const string _type_ = "io.odysz.semantic.jprotocol.AnsonResp";

    string m;
    vector<AnResultset> rs;

    // FIXME: should be {string: VarType}, see java version.
    std::map<std::string, Anson> map;

    /**
     * The exception rejecting the request, java's AnsonResp.ex, e.g. a DocsException
     * of regist_login, deserialized as its subclass if registered, see register_ptr_conv().
     * Null if the request is not rejected, or the server is older than semantic.jserv 1.6.4.
     */
    shared_ptr<SemanticException> ex;

    AnsonResp() : AnsonResp("NA") {}
    AnsonResp(string a) : AnsonBody(a) { Type(_type_); }

    AnsonResp& msg(const string & m) {
        this->m = string{m};
        return *this;
    }
};

template <typename T //anson::AnsonBody
         >
class AnsonMsg: public Anson {
public:
    string version;
    int seq{};

    /**
     * Bodies are proected as the error of a unique-ptr will result in
     * memory error for deletion.
     *
     * Public only as needed for entt registration.
     */
    vector<shared_ptr<T>> body;

    inline static const std::string _type_ = "io.odysz.semantic.jprotocol.AnsonMsg";

    JavaEnum port;

    MsgCode::Code code;

    /**
     * @brief AnsonMsg
     * FIXME this is an error.
     * The argument port must be type of IPort, so WSPort can be used as a parameter.
     * @param port
     */
    AnsonMsg(JavaEnum port) : Anson(_type_, _type_ + '<' + T::_type_), port(port),
        code(MsgCode::Code::ok) { } // ISSUE 0.1.1 shouldn't be MsgCodeEnum::_sentinel_ ?

    AnsonMsg(const JsonOpt* ctx) : AnsonMsg(Port{ctx, "_sentinel_"}) { }

    AnsonMsg(JavaEnum port, const T& body) : AnsonMsg(port) {
        this->Body(body);
    }

    AnsonMsg<T>& Body(const T& body) {
        this->body.push_back(make_shared<T>(body));
        return *this;
    }

    /**
     * The R-value version of AnsonMsg::Body(T&);
     * @brief Body
     * @param b
     * @return this
     * @details
     * These to overriden methods can be merged in the future, like
     * <pre>template<typename U>
     * AnsonMsg<T>& Body(U&& arg) {
     *   // This creates the shared_ptr and handles both copies and moves perfectly
     *   this->body.push_back(std::make_shared<T>(std::forward<U>(arg)));
     *   return *this;
     * }</pre>
     */
    AnsonMsg<T>& Body(T&& body) {
        this->body.push_back(std::make_shared<T>(std::move(body))); // ISSUE move to shared ptr?
        return *this;
    }

    T& Body() const {
        if (body.empty()) {
            throw std::runtime_error(std::format(
                "Body list is empty. port: {}, code: {}, seq: {}", port.valof(), MsgCode::to_string(code), seq));
        }
        return *body.at(0);
    }

    size_t body_size() {
        return body.size();
    }

    AnsonMsg<T>& Code(MsgCode::Code c) {
        code = c;
        return *this;
    }

    AnsonHeader header;
    /**
     * This version shouldn't be there in c++ as the field is always created.
     * If not for requests of session managed tiers, don't call this;
     * if for session tiers, use Header(SessionInf).
     */
    AnsonMsg<T>& Header(const AnsonHeader &header) {
        this->header = header;
        return *this;
    }

    AnsonMsg<T>& Header(const SessionInf &ssInf) {
        this->header = AnsonHeader{ssInf.uid, ssInf.ssid, ssInf.ssToken};
        return *this;
    }
};

class JServUrl : public Anson {
    /*
    void setparts(const HttpParts & parts) {
        this->https = parts.https;
        this->port = parts.port;
        this->scheme = std::move(parts.scheme);
        this->host = std::move(parts.host);
        // if (LangExt::isblank(jprotocol.protocolpath))
        //     this->jprotocol.protocolpath = parts.paths.size() > 0 ? parts.paths[0] : "";
    }
    */
    void seturl(const string& url, HttpParts& parts) {
        Regex::getHttpParts(url, parts);

        this->https = parts.https;
        this->port = parts.port;
        this->scheme = std::move(parts.scheme);
        this->host = std::move(parts.host);
    }

public:
    UrlValidator urlValidator;
    bool https{};
    int port{};
    string scheme;
    string host;

    JProtocol jprotocol;

    JServUrl(const string &url, const JProtocol &jprotocol) : jprotocol(jprotocol.protocolpath, jprotocol.ctx) {
        HttpParts parts;
        seturl(url, parts);
    }

    JServUrl() : JServUrl("", {}) { }

    JServUrl(const string &url, const JsonOpt* ctx) : jprotocol("", ctx) {
        HttpParts parts;
        // seturl(url, parts);
        force_update_protocol(url);
    }

    void force_update_protocol(const string& url) {
        HttpParts parts;
        seturl(url, parts);

        if (parts.paths.size() > 0)
            this->jprotocol.protocolpath = parts.paths[0];
    }

    JServUrl(const string &host, const int port, const JProtocol &jprotocol)
        : JServUrl(std::format("{}:{}", host, port), jprotocol) {}

    string jserv() const {
        const char* scheme_str = LangExt::isblank(this->scheme)
                ? (this->https ? "https" : "http")
                : this->scheme.c_str(); // Both branches are now const char*

        return format("{}://{}:{}/{}",
                scheme_str,
                this->host,
                this->port <= 0 ? 80 : this->port,
                this->jprotocol.protocolpath);
    }

    string wservUri() const {
        return format("{}://{}:{}/{}",
              LangExt::isblank(this->scheme)
                  ? this->https ? "wss" : "ws"
                  : this->scheme,
              this->host,
              this->port <= 0 ? 80 : this->port,
              this->jprotocol.protocolpath);
    }

    bool valid() {
        return !host.empty()
               && jprotocol.ctx
               && port >= 80 && !scheme.empty()
               && jprotocol.ctx
               && urlValidator.isValid(jserv());
    }

    /**
     * @since 0.1.4
     * @brief valid_port
     * @param s port in string
     * @return ok or not
     */
    static bool valid_port(const string& s) {
        string p = LangExt::trim(s);
        return !p.empty() && p.size() <= 5
            && std::all_of(p.begin(), p.end(), [](unsigned char c) { return std::isdigit(c); })
            && validUrlPort(std::stoi(p), {1, 65535});
    }
};

class OnOk_ {
    virtual void ok(const AnsonResp &resp);
};
using OnOk = std::function<void(AnsonResp& resp)>;

/**
 * @brief The OnError class
 * class OnError {
 *     // virtual void err(MsgCode c, string& e, string... args);
 *     virtual void err(MsgCode code, std::string_view msg,std::initializer_list<std::string_view> args);
 * };
 */
using OnError = std::function<void(MsgCode::Code code, const std::string msg, const vector<std::string>& args)>;

/**
 * Error callback with the reply's exception, AnsonResp::ex, e.g. a DocsException,
 * or null if the reply has none (an older server, or a client side error, e.g. exIo).
 * @since 0.1.8
 */
using OnErrx = std::function<void(MsgCode::Code code, const std::string& msg, const shared_ptr<SemanticException>& ex)>;

using OnProgress = std::function<void(const std::string& msg, const string& args)>;

class AnQueryReq : public AnsonBody {

public:
    inline static const string _type_ = "io.odysz.semantic.jserv.R.AnQueryReq";

    /**Main table */
    string mtabl;
    /**Main table alias*/
    string mAlias;

    /**
     * <pre>
     * joins: [join-obj],
     * join-obj: [{t: "j/R/l", tabl: "table-1", as: "t_alais", on: conds}]
     * conds: [cond-obj]
     * cond-obj: {(main-table | alais.)left-col-val op (table-1 | alias2 .)right-col-val}
     * op: '=' | '&lt;=' | '&gt;=' ...</pre>
     */
    vector<vector<string>> joins;

    /**exprs: [expr-obj],
     * expr-obj: {tabl: "b_articles/t_alais", alais: "recId", expr: "recId"}
     *  */
    vector<vector<string>> exprs;

    /**where: [cond-obj], see {@link #joins}for cond-obj.*/
    vector<vector<string>> where;

    /**orders: [order-obj],
     - order-obj: {tabl: "b_articles", field: "pubDate", asc: "true"} */
    vector<vector<string>> orders;

    /**group: [group-obj]
     - group-obj: {tabl: "b_articles/t_alais", expr: "recId" } */
    vector<string> groups;

    int page{};
    int pgsize{};

    vector<string> limt;

    vector<vector<string>> havings;

    AnQueryReq(string a) : AnsonBody(a) { Type(_type_); }

    AnQueryReq() : AnQueryReq(CRUD::R) {}
};

class AnUpdateReq : public AnsonBody {
public:
    inline static const string _type_ = "io.odysz.semantic.jserv.U.AnUpdateeq";

    /**Main table */
    string mtabl;
    AnUpdateReq* Mtabl(string mtbl) {
        mtabl = mtbl;
        return this;
    }

    /**nvs: [nv-obj],
     * nv-obj: {n: "roleName", v: "admin"}
     */
    vector<vector<LangExt::VarType>> nvs;

    /**inserting values, used for "I". 3d array [[[n, v], ...]] */
    vector<vector<vector<LangExt::VarType>>> nvss;

    /**
     * Inserting columns, used for "I".
     * Here a col shouldn't be an expression - so not vector<LangExt::VarType>, unlike that of query.
     */
    vector<string> cols;

    /**
     * Get columns for sql's insert into COLs.
     * @return columns
     */
    vector<string> Cols() { return cols; }

    /**where: [cond-obj], see {@link #joins}for cond-obj.*/
    vector<vector<LangExt::VarType>> where;

    string limt;

    vector<AnUpdateReq> postUpds;

    AnsonHeader header;

    vector<vector<LangExt::VarType>> attacheds;

    AnUpdateReq(string a) : AnsonBody(a) { Type(_type_); }

    AnUpdateReq() : AnUpdateReq(CRUD::D) {}

// protected:
    // AnUpdateReq(string a, string tp) : AnsonBody(a, tp) {}
};

class AnInsertReq : public AnUpdateReq {
public:
    inline static const string _type_ = "io.odysz.semantic.jserv.U.AnInsertReq";

    AnInsertReq(string a) : AnUpdateReq(a) { Type(_type_); }

    AnInsertReq() : AnInsertReq(CRUD::C) {}
};

}
