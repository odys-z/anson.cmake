#pragma once

#include <nlohmann/json.hpp>
#include <entt/entt.hpp>
#include <entt/meta/meta.hpp>
#include <entt/meta/container.hpp>
#include <string>
#include <iostream>
#include <cstdint>
#include <type_traits>

#include "reflect.h"
#include "utils.h"

namespace anson {

using namespace entt;

inline static entt::meta_data find_field_recursive(entt::meta_type type, id_type key) {
    if (auto data = type.data(key); data) {
        return data;
    }

    // base classes
    for (auto [id, base] : type.base()) {
        if (auto data = find_field_recursive(base.type(), key); data) {
            return data;
        }
    }
    return {};
}

template <typename T>
static bool try_write_number(ostream &os, meta_any &inst) {
    if (auto *v = inst.try_cast<const T>()) {
        // Promote 8-bit types so they print as numbers, not characters.
        if constexpr (sizeof(T) == 1 && std::is_integral_v<T>) {
            os << static_cast<int>(*v);
        } else {
            os << *v;
        }
        return true;
    }
    return false;
}

inline static ostream& serialize_prim_value(ostream &os, meta_any &inst,
                                            const vector<string> &valtype, const JsonOpt &opts) {
    if (!opts.primtypes.contains(valtype[0])) {
        anerror(std::format("Cannot serialize [{}]", valtype[0]));
        return os << "null";
    }

    const std::string &kind = opts.primtypes.at(valtype[0]);

    if (!inst) {
        return os << "null";
    }

    if (kind == "string") {
        if (auto *s = inst.try_cast<const std::string>())
            return os << '"' << *s << '"';
    } else if (kind == "boolean") {
        // Must be checked before generic int paths — bool/int are
        // distinct types but easy to conflate in dispatch tables.
        if (auto *b = inst.try_cast<const bool>())
            return os << (*b ? "true" : "false");
    } else if (kind == "int") {
        // Covers every C++ integer width/signedness that might be
        // registered under a single "int" JSON kind. try_cast only
        // succeeds against the exact held type, so each is tried in turn.
        if (try_write_number<int>(os, inst))                 return os;
        if (try_write_number<short>(os, inst))               return os;
        if (try_write_number<long>(os, inst))                return os;
        if (try_write_number<long long>(os, inst))           return os;
        if (try_write_number<unsigned int>(os, inst))        return os;
        if (try_write_number<unsigned short>(os, inst))      return os;
        if (try_write_number<unsigned long>(os, inst))       return os;
        if (try_write_number<unsigned long long>(os, inst))  return os;
        if (try_write_number<int8_t>(os, inst))              return os;
        if (try_write_number<uint8_t>(os, inst))             return os;
        if (try_write_number<char>(os, inst))                return os;
    } else if (kind == "long") {
        if (try_write_number<long>(os, inst))                return os;
        if (try_write_number<long long>(os, inst))           return os;
        if (try_write_number<unsigned long>(os, inst))       return os;
        if (try_write_number<unsigned long long>(os, inst))  return os;
    } else if (kind == "float") {
        if (try_write_number<float>(os, inst))               return os;
    } else if (kind == "double") {
        if (try_write_number<double>(os, inst))              return os;
        if (try_write_number<long double>(os, inst))         return os;
    } else if (kind == "VarType") {
        return LangExt::serialize_var(os, inst, opts);
    }

    return os << "\"serialize error: " << valtype[0] << '"';
}

inline static ostream& serialize_jsonable(ostream &os, meta_any& val,
              const AnsonAst &val_ast, const JsonOpt &opts) {

    if (val_ast.isList) {
        anerror("Simple value is not a list, and shouldn't reach here!");
        return os;
    }

    if (val_ast.isMap) {
        anerror("Simple value is not a map, and shouldn't reach here!");
        return os;
    }

    if (val_ast.isEnum) {
        const AnsonJavaEnumAst * east = static_cast<const AnsonJavaEnumAst*>(&val_ast);
        string res = east->name_of(val);
        return os << '"' << res << '"';
    }

    if (val_ast.isPortEnum) {
        if (auto* je = val.try_cast<const JavaEnum>()) {
            return os << *je;
        } else {
            return os << "null";
        }
    }

    if (val_ast.istring) {
        auto s = val.try_cast<std::string>();
        return os << '\"' << *s << '\"';
    }

    if (val_ast.isJsonable) {
        const IJsonable *jsonval = val.try_cast<const IJsonable>();
        if(jsonval)
            jsonval->toBlock(os, opts);
        else
            anerror(std::format("serialize_jsonable(): Connot convert from meta_any to IJasonalbe: {}",
                                val_ast.dataAnclass));
        return os;
    }
    return os << R"("Cannot handle value of )" << val_ast.anclass << '\"';
}

inline static ostream& serialize_list(ostream& os, const meta_any &list_any,
                                      const vector<string> &val_type, const JsonOpt &opts) ;

inline static ostream& serialize_map(ostream& os, const meta_any &map_any,
                                     const vector<string> &val_type, const JsonOpt &opts) ;

inline static ostream& serialize_envelope(ostream &os, const IJsonable& anson, const JsonOpt &opts,
                                         bool with_type = true);

/**
 * @param field true if inst is a field's value, which is written without "type" if it is of the field's
 * declared type, val_type[0]. Elements of a list and values of a map are always written with "type",
 * as the Java parser can't build them otherwise.
 */
inline static ostream& serialize_val(ostream& os, meta_any &inst,
                       const vector<string> &val_type, const JsonOpt &opts, bool field = false) {
    if (val_type[0].starts_with("list<")) {
        if (inst) {
            vector<string> valtype  = Regex::parseListValtype(val_type[0]);
            serialize_list(os, inst, valtype, opts);
        }
        else
            os << "null";
    }

    else if (val_type[0].starts_with("map<")) {
        vector<string> valtype  = Regex::parseMapValtype(val_type[0]);
        if (inst)
            serialize_map(os, inst, valtype, opts);
        else
            os << "null";
    }
    else {
        AnsonAst* fd_ast = opts.ast<AnsonAst>(val_type[0]);
        if (fd_ast) {
            // a shared_ptr<T>: the object, or null
            if (inst && inst.type().is_pointer_like()) {
                meta_any obj = *inst;
                if (!obj)
                    return os << "null";
                return serialize_val(os, obj, val_type, opts, field);
            }

            // a field of its declared type: no "type"
            if (field && !fd_ast->isEnum && !fd_ast->isPortEnum)
                if (const IJsonable* an = inst.try_cast<const IJsonable>(); an && an->anclass == val_type[0])
                    return serialize_envelope(os, *an, opts, false);

            serialize_jsonable(os, inst, *fd_ast, opts);
        }
        else {
            serialize_prim_value(os, inst, val_type, opts);
        }
    }

    return os;
}

inline static ostream& serialize_list(ostream& os, const meta_any &list_any,
                       const vector<string> &val_type, const JsonOpt &opts) {
    os << '[';
    bool first = true;

    if (auto view = list_any.as_sequence_container(); view) {
        for (auto e : view) {
            if (first) first = false; else os << ',';
            entt::meta_any element_obj = *e;
            if (element_obj) {
                serialize_val(os, element_obj, val_type, opts);
            }
            else
                serialize_val(os, e, val_type, opts);
        }
    }
    else
        anerror(std::format("TODO / ERROR: serialize list of {}, ptr {}. Tip: Is the list value initialized as the same to the type registered?",
                            val_type[0], val_type[1]));

    return os << ']';
}

inline static ostream& serialize_map(ostream& os, const meta_any &map_any,
                       const vector<string> &val_type, const JsonOpt &opts) {
    os << '{';

    if (auto view = map_any.as_associative_container(); view) {
        bool first = true;
        for (auto [k, v] : view) {
            if (first) first = false; else os << ',';
            os << '"' << k.cast<const string&>() << "\": ";
            // os << '"' << Anson::escape(k.cast<const string&>(), opts) << "\": ";

            // The same as serialize_list(): a shared_ptr value is dereferenced.
            entt::meta_any element_obj = *v;
            if (element_obj)
                serialize_val(os, element_obj, val_type, opts);
            else
                serialize_val(os, v, val_type, opts);
        }
    }
    else
        anerror(std::format("serialize_map(): Not an associative container, map<string, {}, ptr {}",
                            val_type[0], val_type[1]));

    return os << '}';
}

/**
 * @brief serialize_fields
 * @param os
 * @param fields
 * @param anson
 * @param first
 * @param opts
 * @return os
 *
 * Debug Notes:
 * 1. forward_as_meta() resolves type at compile time, will fail converting Anson to subclasses.
 *
 * entt::meta_any meta_inst = ast->get_instance(anson);
 * meta_any meta_list = data.get(meta_inst);
 * *  Gemini:
 * *  fail—is because of Type Erasure and Registration Mismatch.
 * * In EnTT, forward_as_meta is a template function. Its behavior depends entirely on
 * * the static type of the argument passed to it at the call site.
 * * In your serialize_fields function, the parameter anson is likely defined as a
 * * reference to the base class: anson::Anson& anson.
 * * When you call forward_as_meta(anson), the compiler resolves this to
 * * forward_as_meta<anson::Anson>(anson).
 *
 * 2. The debugger observer effect.
 * code: meta_any meta_list2 = ast->get_field_instance(anson, fn);
 * Now meta_list2.node can be '0x0' in debugger view.
 * To observe the spooky entanglement, use this code and see the instance address:
 * * if (meta_list2.type() == entt::resolve(ast->enttypeid)) {
 * *     andebug("vector<shared_ptr< ...        ...");
 * * }
 */
inline static ostream& serialize_fields(ostream &os,
                    const map<string, AnsonField> &fields, const IJsonable& anson, const JsonOpt &opts) {

     if (fields.size() > 0) {

        AnsonAst *ast = opts.ast<AnsonAst>(anson.anclass);

        bool first = true;
        for (auto[fn, f] : fields) {
            if (!opts.serialize_type && "type" == fn)
                continue;

            entt::meta_any meta_val = ast->get_field_instance(anson, fn);

            if (first) first = false; else os << ",";

            os << '\"' << fn << R"(": )";
            // os << '\"' << Anson::escape(string{fn}, opts) << R"(": )";
            serialize_val(os, meta_val, vector<string>{LangExt::trim(f.dataAnclass), f.isptr}, opts, true);
        }
    }
    return os;
}

inline static ostream& serialize_kvs(ostream &os, const IJsonable& anson, const JsonOpt &opts) {

    AnsonAst *ast = opts.ast<AnsonAst>(anson.anclass);
    bool comma_by_base = false;
    // if (opts.has_ast(ast->baseAnclass)) {
    //     AnsonAst *base_ast = opts.asts->at(ast->baseAnclass).get();
    //     // if (opts.has_ast(base_ast->dataAnclass)) {
    //         auto base_fields = opts.asts->at(base_ast->dataAnclass)->fields;
    //         serialize_fields(os, base_fields, anson, opts);

    //         comma_by_base = base_fields.size() > 0;
    //     // }
    // }

    AnsonAst *base_ast = ast;
    while (opts.has_ast(base_ast->baseAnclass)) {
        base_ast = opts.asts->at(base_ast->baseAnclass).get();
        auto base_fields = opts.asts->at(base_ast->dataAnclass)->fields;

        if (comma_by_base && base_fields.size() > 0) os << ",";

        serialize_fields(os, base_fields, anson, opts);
        comma_by_base |= base_fields.size() > 0;
    }

    auto fields = ast->fields;
    if (comma_by_base && fields.size() > 0) os << ",";

    return serialize_fields(os, fields, anson, opts);
}

/**
 * @param with_type false for a field's value of the field's declared type, see serialize_val().
 */
inline static ostream& serialize_envelope(ostream &os, const IJsonable& anson, const JsonOpt &opts,
                                         bool with_type) {
    os << '{';
    with_type = with_type && opts.serialize_type;
    if (with_type) {
        os << R"("type": ")" + anson.type + '"';
    }

    AnsonAst *ast = opts.ast<AnsonAst>(anson.anclass);
    if (ast && ast->fields.size() > 0 && with_type) os << ",";

    serialize_kvs(os, anson, opts);
    return  os << '}';
}

inline void Anson::toEnvelope(const IJsonable& jsonable, ostream& os, const JsonOpt& opts) {
    serialize_envelope(os, jsonable, opts);
}

inline const IJsonable* Anson::toBlock(ostream& os, const JsonOpt& opts) const {
    toEnvelope(*this, os, opts);
    return this;
}

struct ParseNode {
    meta_any instance;

    /** The EnTT type of val_astid: list.value_type(), map.mapped_type(), or the object's type. */
    meta_type entt_metatype;
    /**
     * The AST id of the values in the node: the element type of a list, the value type of a map,
     * or, for an object, the object's own type.
     */
    string val_astid;
    bool is_val_ptr = false;

    bool is_list = false;
    bool is_map = false;

    /**
     * An object not built yet, waiting for its first key: if that is "type", the object is built
     * of the type named in json, otherwise of the declared type, val_astid, see EnTTSaxParser::build().
     */
    bool pending = false;

    id_type activekey = 0;
    string map_key;
};

template<typename T>
class EnTTSaxParser : public nlohmann::json_sax<nlohmann::json> {
private:

    id_type active_key{0};

    AnsonAst* find_field_ast(const AnsonAst *inst_ast, const std::string &fieldname) {
        AnsonAst *base_ast = nullptr;
        if (inst_ast->fields.contains(fieldname))
            return contxt->ast<AnsonAst>(inst_ast->fields.at(fieldname).dataAnclass);
        else if (!LangExt::isblank(inst_ast->baseAnclass) &&
                (base_ast = contxt->ast<AnsonAst>(inst_ast->baseAnclass)))
            return find_field_ast(base_ast, fieldname);

        return nullptr;
    }

    /**
     * Converts a JSON scalar to the declared type of the value going into node,
     * the same way whether node is a list, a map or an object (the field of key):
     *
     * - VarType: wrapped into a VarType;
     * - a port enum or an enum: constructed from the string value;
     * - another type with an AST, i.e. an Anson: not set (yet);
     * - otherwise the scalar itself, converted by EnTT when it is put.
     *
     * @param node the node the value is going into, see put().
     * @param key the field key, if node is an object.
     * @return the value, or an empty meta_any if it cannot be (or is not to be) set.
     */
    template<typename V>
    meta_any to_value(ParseNode& node, id_type key, V&& val) {
        using Tv = std::decay_t<V>;

        // the declared type of the value: of a list element, a map value, or a field
        meta_type val_type;
        AnsonAst *val_ast = nullptr;    // null for primitive types, e.g. string, VarType

        if (node.is_list || node.is_map) {
            val_type = node.entt_metatype;
            val_ast = contxt->ast<AnsonAst>(node.val_astid);
        }
        else {
            auto data = find_field_recursive(node.instance.type(), key);
            if (!data) {
                // Debug Notes: to avoid error: SEH exception, don't call node.instance.type().name()
                anerror(std::format("to_value(): Cannot find field by key-id: {}, map_key: {}",
                                    key, node.map_key));
                return {};
            }
            if (!contxt->has_ast(node.val_astid)) {
                anerror(string_view("to_value(): Cannot find AST "s + node.val_astid));
                return {};
            }
            val_type = data.type();
            val_ast = find_field_ast(contxt->ast<AnsonAst>(node.val_astid), std::string{data.name()});
        }

        if (val_type == entt::resolve<LangExt::VarType>()) {
            // Create the variant explicitly, so EnTT doesn't have to guess.
            LangExt::VarType variant_val;
            if constexpr (std::is_constructible_v<LangExt::VarType, Tv>)
                variant_val = std::forward<V>(val);
            else
                // FIXME this is a big problem - can be types other than string, e.g. bool -> "1".
                variant_val = std::to_string(val);
            return meta_any{std::move(variant_val)};
        }

        if (val_ast == nullptr)
            return meta_any{std::forward<V>(val)};

        std::string string_val;
        if constexpr (std::is_same_v<Tv, std::string>)
            string_val = val;
        else if constexpr (std::is_same_v<Tv, bool>)
            string_val = val ? "true" : "false";
        else
            string_val = std::to_string(val);

        if (val_ast->isPortEnum) {
            // AnsonMsg.port is a type of IPort, can be types otherthan registered.
            // The declared type is not enough.
            // 39fc96b72ae778d024c9ea21bc17bd16c9a60707
            entt::meta_type enumtype = entt::resolve(val_ast->enttypeid);
            return enumtype.construct(contxt, string_val);
        }
        if (val_ast->isEnum)
            return ((AnsonJavaEnumAst*)val_ast)->get_field_instance(Anson(), string_val);

        andebug(std::format("to_value(): Ignoring a scalar of type {}", val_ast->anclass));
        return {};
    }

    /**
     * Puts a value into node: the one place to set a deserialized value,
     * a JSON scalar (see to_value()), a finished object, or a finished list.
     *
     * - node.is_list: appends to the list, as a shared_ptr if node.is_val_ptr;
     * - node.is_map: inserts with the key node.map_key, as a shared_ptr if node.is_val_ptr;
     * - otherwise: sets the field of node.instance with key.
     */
    bool put(ParseNode& node, id_type key, meta_any val) {
        if (node.is_list || node.is_map) {
            // list<shared_ptr<T>, map<string, shared_ptr<T>
            if (node.is_val_ptr && !(val = to_ptr(std::move(val), node.val_astid)))
                return false;

            if (node.is_list) {
                auto view = node.instance.as_sequence_container();
                if (view && view.insert(view.end(), std::move(val))) {
                    andebug("put(): List size: " + std::to_string(view.size()));
                    return true;
                }
                anerror("put(): Failed to append a value to list<"s + node.val_astid);
                return false;
            }
            else {
                auto view = node.instance.as_associative_container();
                if (view && view.insert(meta_any{node.map_key}, std::move(val))) {
                    andebug("put(): Map size: " + std::to_string(view.size()));
                    return true;
                }
                anerror(std::format("put(): Failed to insert [{}] into map<string, {} (type mismatch or the key exists)",
                                    node.map_key, node.val_astid));
                return false;
            }
        }

        auto data = find_field_recursive(node.instance.type(), key);
        if (!data) {
            anerror(std::format("put(): Cannot find field by key-id: {}, map_key: {}", key, node.map_key));
            return false;
        }
        // a shared_ptr<T> field
        if (data.type().is_pointer_like() && val && !val.type().is_pointer_like()
            && !(val = to_ptr(std::move(val), std::string{data.name()})))
            return false;

        if (!data.set(node.instance, std::move(val))) {
            anerror("put(): Failed to set "s + std::string{data.name()});
            return false;
        }
        return true;
    }

    /**
     * Wraps an object into a shared_ptr, with its registered function create_ptr.
     * For a slot declared as shared_ptr<Base> to hold it, the conversion
     * shared_ptr<T> -> shared_ptr<Base> must be registered, see register_ptr_conv().
     */
    meta_any to_ptr(meta_any val, const std::string& slot_name) {
        meta_type obj_type = val.type();
        auto create_ptr = obj_type.func("create_ptr"_hs);
        if (!create_ptr) {
            anerror(std::format("to_ptr(): function create_ptr({}) is not registered, for {}.",
                                std::string{obj_type.info().name()}, slot_name));
            return {};
        }
        meta_any ptr = create_ptr.invoke(val);
        if (!ptr)
            anerror("to_ptr(): create_ptr() failed for "s + slot_name);
        return ptr;
    }

    /** Whether the AST subclass is base or derives from it, following AnsonAst::baseAnclass. */
    bool is_subclass(const std::string& subclass, const std::string& base) {
        std::string c = subclass;
        for (int depth = 0; !LangExt::isblank(c) && depth < 64; depth++) {
            if (c == base)
                return true;
            if (!contxt->has_ast(c))
                return false;
            c = contxt->ast<AnsonAst>(c)->baseAnclass;
        }
        return false;
    }

    /**
     * Builds the pending object of node, the top of the stack, at its first key (see key()).
     *
     * The object is of the type named by "type" in json, if that is a subclass of the declared type,
     * node.val_astid, and the slot can hold it, i.e. is a shared_ptr (a field, a list element, or a map value).
     * Otherwise it is of the declared type, with a warning if json named another type.
     *
     * Same as before, an object of the declared type in a field held by value is the member itself.
     *
     * @param json_type the value of "type", or empty if the object has no leading "type".
     */
    bool build(ParseNode& node, const std::string& json_type) {
        node.pending = false;
        if (stack.size() < 2) {
            anerror("build(): An object to be built without a parent.");
            return false;
        }
        ParseNode& parent = stack[stack.size() - 2];

        const std::string declared = node.val_astid;
        std::string actual = declared;

        meta_data field;    // if parent is an object
        bool ptr_slot = false;
        if (parent.is_list || parent.is_map)
            ptr_slot = parent.is_val_ptr;
        else {
            field = find_field_recursive(parent.instance.type(), node.activekey);
            ptr_slot = field && field.type().is_pointer_like();
        }

        if (!LangExt::isblank(json_type) && json_type != declared) {
            if (!is_subclass(json_type, declared))
                anwarn(std::format("build(): {} is not a subclass of the declared type {}, which is used instead.",
                                   json_type, declared));
            else if (!ptr_slot)
                anwarn(std::format("build(): A {} is held by value, can't be a {}. The declared type is used. "
                                   "Declare it as a shared_ptr for a subclass.",
                                   declared, json_type));
            else
                actual = json_type;
        }

        if (actual == declared && field && !ptr_slot)
            node.instance = field.get(parent.instance);
        else {
            meta_type type = resolve(hashed_string{actual.c_str()});
            if (type)
                node.instance = type.construct();
            if (!node.instance) {
                anerror("build(): Cannot construct an object of "s + actual);
                return false;
            }
        }

        node.val_astid = actual;
        node.entt_metatype = node.instance.type();
        return true;
    }

    /** Sets a JSON scalar into the top node. */
    template<typename V>
    void set_value(V&& val) {
        if (stack.empty()){
            anerror("set_value(): setting val to empty object");
            return;
        }

        auto& top = stack.back();
        if (!top.is_list && !top.is_map && active_key == 0)
            return;

        if (meta_any v = to_value(top, active_key, std::forward<V>(val)); v)
            put(top, active_key, std::move(v));
    }

public:
    const JsonOpt *contxt = nullptr;

    std::deque<ParseNode> stack;

    /**
     * Parser for AST loading.
     * When parsing AST strings, the ast_id can be different to obj.anclass.
     *
     * @brief EnTTSaxParser
     * @param obj
     * @param ast_id
     * @param opts
     */
    EnTTSaxParser(T& obj, std::string ast_id, const JsonOpt *opts)
            // : contxt(opts == nullptr ? IJsonable::contxt_ptr : opts) {
            : contxt(opts) {
        push(obj, ast_id);
        // contxt = opts == nullptr ? IJsonable::contxt_ptr : opts;
        active_key = 0;
    }

    EnTTSaxParser(T& obj, const JsonOpt *opts) : EnTTSaxParser(obj, obj.anclass, opts) {}

    bool start_object(std::size_t size) override {
        if (active_key != 0 && !stack.empty()) {
            ParseNode top = stack.back();
            meta_type type = top.instance.type();
            auto datafield = find_field_recursive(type, active_key);
            if (datafield) {
                std::string fieldname{datafield.name()};
                andebug("start_obj(): Starting object, field name: "s + fieldname);

                if (contxt->asts->contains(top.val_astid)) {
                    AnsonAst *ast = contxt->ast<AnsonAst>(top.val_astid);
                    std::string fd_astid;

                    // Notes 26 Mar 2026:
                    // Fields is the definition of an AST, and must be merged back to a being loading AST.
                    // The loading of AST according to AST stop the recursive traversal here.
                    // As fields itself has no chances to register the type of a map.
                    if ("fields" == fieldname && contxt->is_ast(ast->type)) {
                        fd_astid = "map<string,"s + AnsonField_type;
                        meta_any inst = datafield.get(stack.back().instance);
                        AnsonField field_confg = ast->fields[fieldname];
                        field_confg.fieldname = fieldname;
                        push_map(inst, active_key, fd_astid);
                    }

                    else {
                        fd_astid = ast->find_field_astid(contxt->asts, fieldname);

                        if (contxt->asts->contains(fd_astid))
                            push_pending(fd_astid, active_key);
                        else { // e.g. map<string, string
                            meta_any inst = datafield.get(stack.back().instance);
                            push_map(inst, active_key, fd_astid);
                        }
                    }
                }
            } else if (top.is_map) {
                // e.g. val_type = AnsonField in a Map, the top.instance. String in map won't reach here, starting obj.
                std::string fieldname = top.map_key;
                andebug(std::format("start_obj(): Starting object in map, field key: {}", active_key));

                std::string fd_astid;
                if (contxt->asts->contains(top.val_astid)) {
                    AnsonAst *ast = contxt->ast<AnsonAst>(top.val_astid);
                    fd_astid = top.val_astid;

                    push_pending(fd_astid, active_key);
                }
            } else if (top.is_list) {
                // top.map_key should be empty;
                andebug(std::format("start_obj(): Starting object in list, field key: {}", active_key));

                if (contxt->asts->contains(top.val_astid)) {
                    AnsonAst *ast = contxt->ast<AnsonAst>(top.val_astid);

                    std::string fd_astid;
                    fd_astid = top.val_astid;
                    push_pending(fd_astid, active_key);
                }
                else
                    anerror("start_obj(): Cannot find ast "s + top.val_astid);

            } else {
                anerror(std::format(
                    "start_obj(): Starting object, cannot find object field, key: {}, type: {}, top.map_key: {}",
                    std::to_string(active_key), top.val_astid, top.map_key));

                datafield = find_field_recursive(type, active_key); // debug
                anerror(type.info().name());
                return true;
            }
        } else if (stack.empty()) {
            // This is the root object.
            anerror("start_obj(): Starting object with empty stack.");
            return true;
        }
        return true;
    }

    bool key(string_t& val) override {
        active_key = hashed_string{val.c_str()};
        andebug(std::format("key(): deserializing key {} (id: {})", val, active_key));

        if (!stack.empty()) {
            if (stack.back().pending && val != "type")
                // the first key is not "type": an object of the declared type
                build(stack.back(), "");
            stack.back().map_key = val;
        }

        return true;
    }

    bool end_object() override {
        if (stack.size() > 1) {
            if (stack.back().pending)
                // {}: an object of the declared type
                build(stack.back(), "");

            ParseNode top = stack.back();
            stack.pop_back();

            // the finished object goes into its parent: a field, a map, or a list
            if (!stack.empty() && top.activekey != 0)
                put(stack.back(), top.activekey, std::move(top.instance));

            active_key = top.activekey;
        }
        // else: TODO needing a stack resetting for re-enter.
        return true;
    }

    // 2. Data Type Handling
    bool number_float(number_float_t val, const string_t&) override {
        set_value(static_cast<float>(val));
        return true;
    }

    bool number_integer(number_integer_t val) override {
        set_value(static_cast<int>(val));
        return true;
    }

    bool string(string_t& val) override {
        andebug(std::format("string(): {}, top.is_list: {}, top.is_map: {}, map_key: {}",
                val, stack.back().is_list, stack.back().is_map, stack.back().map_key));

        if (!stack.empty() && stack.back().pending) {
            // the value of the first key, "type"
            build(stack.back(), val);
            std::string built = stack.back().val_astid;
            set_value(built);
            return true;
        }

        set_value(val);
        return true;
    }

    bool boolean(bool val) override {
        set_value(val);
        return true;
    }

    bool null() override { return true; }

    bool number_unsigned(number_unsigned_t val) override {
        set_value(static_cast<uint64_t>(val));
        return true;
    }

    bool binary(binary_t&) override { return true; }
    bool start_array(std::size_t s) override {

        // andebug(std::format("start_array(): [0] list container addr: {:P}",
        //         (void*)stack.front().instance.try_cast<Anson>()));

        if (active_key != 0 && !stack.empty()) {
            auto data = find_field_recursive(stack.back().instance.type(), active_key);
            if (data) {
                std::string fieldname{data.name()};
                andebug(std::format("start_array(): starting, field key {}, name {}",
                                    active_key, fieldname));

                std::string val_astid;
                AnsonAst *ast = contxt->ast<AnsonAst>(stack.back().val_astid);
                if (!ast) {
                    anerror(std::format("start_array(): Cannot find list value type {}.",
                                        stack.back().val_astid));
                }
                else
                    val_astid = ast->find_field_astid(contxt->asts, fieldname);

                meta_any list = data.get(stack.back().instance);
                push_list(list, active_key, val_astid);

                andebug(std::format("start_array(): [1] list container addr: {:P}",
                        (void*)stack.front().instance.try_cast<Anson>()));
            }
            else if (stack.back().is_map) { // map<string, list<...
                vector<std::string> valtype = Regex::parseListValtype(stack.back().val_astid); // debug
                if (!LangExt::has_ctor(stack.back().val_astid)) {
                    anerror("start_array(): Not able to create list value without var_ctor in map of map<string, "
                            + stack.back().val_astid);
                    return false;
                }
                else {
                    meta_any list = LangExt::call_ctor(stack.back().val_astid);
                    push_list(list, active_key, stack.back().val_astid);
                }
            }
            else if (stack.back().is_list) { // list<list<...
                vector<std::string> valtype = Regex::parseListValtype(stack.back().val_astid); // debug
                if (!LangExt::has_ctor(stack.back().val_astid)) {
                    anerror("start_array(): Not able to create list value without var_ctor in list of list<"
                            + stack.back().val_astid);
                    return false;
                }
                else {
                    meta_any list = LangExt::call_ctor(stack.back().val_astid);
                    push_list(list, active_key, stack.back().val_astid);
                }
            }
        }
        return true;
    }

    bool end_array() override {
        if (!stack.empty() && stack.back().is_list) {
            ParseNode top = stack.back();
            stack.pop_back();

            // the finished list goes into its parent: a field, a map (map<string, list<...), or a list (list<list<...)
            if (!stack.empty() && top.activekey != 0) {
                andebug(std::format("end_array(): putting a list of {}, size {}", top.val_astid,
                        top.instance.as_sequence_container() ? top.instance.as_sequence_container().size() : 0));
                put(stack.back(), top.activekey, std::move(top.instance));
            }
        }
        return true;
    }


    /////////////////////////////////////////////////////////////////
    bool parse_error(std::size_t s, const std::string& e, const nlohmann::detail::exception& x) override {

        anerror(std::format("Parse error [TODO call onError()]:\nsize: {}, e: {}, what: {}]",
                            s, e, x.what()));
        if (stack.size() > 0) {
            ParseNode top = stack.back();
            anerror(std::format("stack top: [val_astid: {}, map_key: {}, is_list {}, is_map {}]",
                                top.val_astid, top.map_key, top.is_list, top.is_map));
        }
        return false;
    }

    void push(T &obj, std::string astid) {
        push_obj(forward_as_meta(obj), astid, 0);
    }

    /**
     * Pushes an object of the declared type astid, to be built by build() at its first key.
     */
    void push_pending(const std::string& astid, id_type active_key) {
        stack.push_back({.entt_metatype = resolve(hashed_string{astid.c_str()}),
                         .val_astid = astid, .is_list = false, .is_map = false,
                         .pending = true, .activekey = active_key});
    }

    void push_obj(meta_any inst, const std::string& astid, id_type active_key) {
        meta_type type = inst.type();
        stack.push_back({.instance = std::move(inst), .entt_metatype=type,
                         .val_astid=astid, .is_list=false, .is_map=false,
                         .activekey=active_key});
    }

    void push_list(meta_any ref, id_type active_key, std::string list_type) {
        vector<std::string> val_anclass = Regex::parseListValtype(list_type);
        andebug(std::format("List value data class: {}, ptr {}", val_anclass[0], val_anclass[1]));

        bool is_ptr = val_anclass[1] == "true";

        auto view = ref.as_sequence_container();
        stack.push_back({.instance = ref,
                         .entt_metatype=view ? view.value_type() : meta_type{},
                         .val_astid=val_anclass[0],
                         .is_val_ptr=is_ptr,
                         .is_list=true, .is_map=false,
                         .activekey=active_key,
        });
    }

    void push_map(meta_any &map_inst, const id_type active_key, const std::string & map_type) {

        vector<std::string> val_anclass = Regex::parseMapValtype(map_type);
        andebug(std::format("push_map(): Map value data class: {}, ptr {}", val_anclass[0], val_anclass[1]));

        auto view = map_inst.as_associative_container();
        stack.push_back({.instance = map_inst,
                         .entt_metatype=view ? view.mapped_type() : meta_type{},
                         .val_astid=val_anclass[0],
                         .is_val_ptr=(val_anclass[1] == "true"),
                         .is_list=false, .is_map=true,
                         .activekey=active_key,
        });
    }
};

template<typename T>
inline static bool parse(const string& json, T &an, const JsonOpt *opts) {
    EnTTSaxParser handler{an, opts};
    if (!handler.contxt || !handler.contxt->asts || handler.contxt->asts->size() == 0)
        throw new AnsonException("Cannot deserialize json without contxt asts registered.");
    return nlohmann::json::sax_parse(json, &handler);
}

inline static string to_aststring(const AstMap &asts, const string & astid) {
    string fields;

    AnsonAst *ast = asts.at(astid).get();

    for (auto& [fn, f] :ast->fields)
        fields += std::format("\n\t{}: {}", fn, f.dataAnclass);

    return std::format("{}: {} [{}\n\t]", astid, ast->baseAnclass, fields);
}

inline static vector<string> to_aststring(const AstMap &asts) {
    vector<string> sv;
    sv.push_back("astid: ast.dataAnclass -> ast.dataBaseAst");
    for (auto& [k, v] : asts) {
        string fields;
        for (auto& [fn, f] : v->fields)
            fields += std::format("\n\t{}: {}", f.fieldname, f.dataAnclass);
        sv.push_back(std::format("{}: {} -> {} [{}\n\t]", k, v->dataAnclass, v->baseAnclass, fields));
    }
    return sv;
}

inline static string map2str(const map<string, vector<LangExt::VarType>>& m, const JsonOpt& opts) {
    std::stringstream os;
    if (!LangExt::has_ctor("list<VarType")) {
        anwarn("Cannot deserialize map without Ctor of List<VarType been registered.");
        os << "Cannot deserialize List<VarType.";
    }
    else
        serialize_map(os, entt::meta_any(m), {"list<VarType", "false"}, opts);
    return std::move(os).str();
}

inline static string map2str(const map<string, vector<string>>& m, const JsonOpt& opts) {
    std::stringstream os;
    serialize_map(os, entt::meta_any(m), {"list<string", "false"}, opts);
    return std::move(os).str();
}
}

