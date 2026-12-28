// SPDX-License-Identifier: Apache-2.0

// C++ includes
#include <tuple>

// Euclid includes
#include <euclid/cdk/Json.h>
#include <euclid/cdk/eag/Eag.h>

namespace Euclid::CDK::EAG {

    namespace {

        /**
         * @brief A JSON array of strings, for the payload fields that take a list.
         */
        boost::json::array stringsOf(const std::vector<std::string> &values) {
            boost::json::array array;
            for (const auto &value: values) array.emplace_back(value);
            return array;
        }

        /**
         * @brief A field sent only when it says something.
         *
         * @par
         * The server reads a field that is present, whatever it holds, and falls back to a default
         * only when it is absent - so an empty namespace sent along would publish the route at the
         * account root instead of in the session's namespace, and an empty authentication would be
         * refused outright rather than read as "NONE".
         */
        void putIfSet(boost::json::object &payload, const std::string &field, const std::string &value) {
            if (!value.empty()) payload[field] = value;
        }

        /**
         * @brief A field of an update, sent only when the caller named it.
         */
        template<typename T>
        void put(boost::json::object &payload, const std::string &field, const std::optional<T> &value) {
            if (!value.has_value()) return;
            if constexpr (std::is_same_v<T, std::vector<std::string>>) {
                payload[field] = stringsOf(*value);
            } else {
                payload[field] = *value;
            }
        }

        /**
         * @brief What an update names, for the two actions that apply one: update-route to the
         * route itself, and copy-route to a copy of it.
         */
        void putChanges(boost::json::object &payload, const UpdateRouteOptions &options) {
            put(payload, "path", options.path);
            put(payload, "applicationId", options.applicationId);
            put(payload, "moduleTarget", options.moduleTarget);
            put(payload, "moduleAction", options.moduleAction);
            put(payload, "methods", options.methods);
            put(payload, "authentication", options.authentication);
            put(payload, "type", options.type);
            put(payload, "bucket", options.bucket);
            put(payload, "keyPrefix", options.keyPrefix);
            put(payload, "maxBytes", options.maxBytes);
            put(payload, "partSize", options.partSize);
            put(payload, "contentTypes", options.contentTypes);
            put(payload, "timeout", options.timeout);
            put(payload, "region", options.region);
            // "namespace" on the wire, as in EAP and ETS.
            put(payload, "namespace", options.nameSpace);
            put(payload, "active", options.active);
            put(payload, "allowedSources", options.allowedSources);
        }

    }// namespace

    Eag::Eag(const EAM::Session &session) : ModuleClient(session, std::string(EAG::Target)) {}

    // -- publishing ---------------------------------------------------------------------------------

    Route Eag::CreateRoute(const std::string &routeId, const std::string &path,
                           const std::string &applicationId, const RouteOptions &options) const {

        boost::json::object payload{
                {"routeId", routeId},
                {"path", path},
                {"type", std::string(TypeProxy)},
                {"applicationId", applicationId},
        };
        ApplyRouteOptions(payload, options);

        return RouteOf("create-route", payload);
    }

    Route Eag::CreateModuleRoute(const std::string &routeId, const std::string &path,
                                 const std::string &moduleTarget, const std::string &moduleAction,
                                 const RouteOptions &options) const {

        boost::json::object payload{
                {"routeId", routeId},
                {"path", path},
                {"type", std::string(TypeProxy)},
                {"moduleTarget", moduleTarget},
                {"moduleAction", moduleAction},
        };
        ApplyRouteOptions(payload, options);

        return RouteOf("create-route", payload);
    }

    Route Eag::CreateUploadRoute(const std::string &routeId, const std::string &path,
                                 const std::string &bucket, const UploadRouteOptions &options) const {

        boost::json::object payload{
                {"routeId", routeId},
                {"path", path},
                {"type", std::string(TypeUpload)},
                {"bucket", bucket},
                {"keyPrefix", options.keyPrefix},
                {"maxBytes", options.maxBytes},
                {"partSize", options.partSize},
                {"contentTypes", stringsOf(options.contentTypes)},
        };
        ApplyRouteOptions(payload, options.route);
        // The upload route's own, which is not defaulted to NONE and overrides whatever the common
        // options carry - an upload route that is not authenticated is refused by the server.
        putIfSet(payload, "authentication", options.authentication);

        return RouteOf("create-route", payload);
    }

    Route Eag::UpdateRoute(const std::string &routeId, const UpdateRouteOptions &options) const {

        boost::json::object payload{{"routeId", routeId}};
        putChanges(payload, options);

        return RouteOf("update-route", payload);
    }

    Route Eag::SetRouteActive(const std::string &routeId, const bool active) const {
        return UpdateRoute(routeId, {.active = active});
    }

    Route Eag::CopyRoute(const std::string &routeId, const std::string &newRouteId, const UpdateRouteOptions &changes) const {

        boost::json::object payload{{"routeId", routeId}};
        // Left out when empty: absent is what keeps the original's name.
        putIfSet(payload, "newRouteId", newRouteId);
        putChanges(payload, changes);

        return RouteOf("copy-route", payload);
    }

    Route Eag::RenameRoute(const std::string &routeId, const std::string &newRouteId) const {
        return RouteOf("rename-route", {{"routeId", routeId}, {"newRouteId", newRouteId}});
    }

    void Eag::DeleteRoute(const std::string &routeId) const {
        std::ignore = Call("delete-route", {{"routeId", routeId}});
    }

    // -- reading ------------------------------------------------------------------------------------

    std::vector<Route> Eag::ListRoutes(const std::string &pathPrefix, const std::string &matchType) const {

        boost::json::object payload{{"prefix", pathPrefix}};
        putIfSet(payload, "matchType", matchType);

        std::vector<Route> routes;
        for (const auto &document: Json::Documents(Call("list-routes", payload), "routes")) {
            routes.push_back(ToRoute(document));
        }
        return routes;
    }

    long Eag::GetRouteCount(const std::string &pathPrefix, const std::string &matchType) const {
        boost::json::object payload{{"prefix", pathPrefix}};
        putIfSet(payload, "matchType", matchType);
        return NumberOf("get-route-count", payload, "count");
    }

    Route Eag::GetRoute(const std::string &routeId) const {
        return RouteOf("get-route", {{"routeId", routeId}});
    }

    ListenersResult Eag::ListListeners() const {
        return ToListenersResult(Call("list-listeners"));
    }

    // -- who may reach a route ------------------------------------------------------------------------

    AllowedSources Eag::ListAllowedSources(const std::string &routeId) const {
        return ToAllowedSources(Call("list-allowed-sources", {{"routeId", routeId}}));
    }

    AllowedSources Eag::AddAllowedSources(const std::string &routeId, const std::vector<std::string> &sources) const {
        return ToAllowedSources(Call("add-allowed-source", {{"routeId", routeId}, {"sources", stringsOf(sources)}}));
    }

    AllowedSources Eag::RemoveAllowedSources(const std::string &routeId, const std::vector<std::string> &sources, const bool open) const {
        const boost::json::object payload{{"routeId", routeId}, {"sources", stringsOf(sources)}, {"open", open}};
        return ToAllowedSources(Call("remove-allowed-source", payload));
    }

    // -- monitoring ---------------------------------------------------------------------------------

    boost::json::object Eag::Metrics() const {
        return Call("get-metrics");
    }

    Route Eag::RouteOf(const std::string &action, const boost::json::object &payload) const {
        return ToRoute(Call(action, payload));
    }

    void Eag::ApplyRouteOptions(boost::json::object &payload, const RouteOptions &options) {
        payload["methods"] = stringsOf(options.methods);
        payload["active"] = options.active;
        // Left out when it is zero, like the strings below. The server would take a zero as the
        // same thing - its default - so this is tidiness rather than correctness: a route that says
        // nothing about a timeout reads as one that was never given one.
        if (options.timeout > 0) payload["timeout"] = options.timeout;
        putIfSet(payload, "authentication", options.authentication);
        putIfSet(payload, "namespace", options.nameSpace);
        putIfSet(payload, "region", options.region);
        if (!options.allowedSources.empty()) payload["allowedSources"] = stringsOf(options.allowedSources);
    }

}// namespace Euclid::CDK::EAG
