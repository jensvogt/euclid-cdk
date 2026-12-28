// SPDX-License-Identifier: Apache-2.0

// C++ includes
#include <tuple>
#include <utility>

// Euclid includes
#include <euclid/cdk/Errors.h>
#include <euclid/cdk/Url.h>
#include <euclid/cdk/eam/Session.h>

namespace Euclid::CDK::EAM {

    namespace {

        namespace http = boost::beast::http;

    }// namespace

    Session::Session(SessionOptions options)
        : _options(std::move(options)), _client(_options.baseUrl, _options.connection) {
        if (_options.signingScheme == nullptr) _options.signingScheme = &SigningScheme::Rfc9421();
    }

    // -- identity -------------------------------------------------------------------------------

    const std::string &Session::BaseUrl() const { return _options.baseUrl; }

    const std::string &Session::Token() const { return _options.token; }

    const std::string &Session::UserId() const { return _options.userId; }

    const std::string &Session::AccountId() const { return _options.accountId; }

    const std::string &Session::Region() const { return _options.region; }

    const std::string &Session::AccessKeyId() const { return _options.accessKeyId; }

    const std::string &Session::SecretAccessKey() const { return _options.secretAccessKey; }

    bool Session::IsAdmin() const { return _options.isAdmin; }

    const std::string &Session::Namespace() const { return _options.nameSpace; }

    const boost::json::object &Session::Raw() const { return _options.raw; }

    std::string Session::Authority() const { return Url::AuthorityOf(_options.baseUrl); }

    const SigningScheme &Session::Scheme() const { return *_options.signingScheme; }

    void Session::SetScheme(const SigningScheme &scheme) { _options.signingScheme = &scheme; }

    void Session::SetTokenProvider(std::function<std::string()> provider) { _tokenProvider = std::move(provider); }

    std::string Session::CurrentToken() const {
        return _tokenProvider ? _tokenProvider() : _options.token;
    }

    Credentials::Entry Session::ToCredentialsEntry() const {
        return {
                .token = _options.token,
                .userId = _options.userId,
                .accountId = _options.accountId,
                .region = _options.region,
                .accessKeyId = _options.accessKeyId,
                .secretAccessKey = _options.secretAccessKey,
                .isAdmin = _options.isAdmin,
                .nameSpace = _options.nameSpace,
                .baseUrl = _options.baseUrl,
        };
    }

    const HttpClient &Session::Client() const { return _client; }

    // -- users ----------------------------------------------------------------------------------

    Page<User> Session::ListUsers(const ListOptions &options) const {
        return ToPage<User>(Call("list-users", ListPayload(options, "userId")), "users", ToUser);
    }

    User Session::GetUser(const std::string &userId) const {
        return ToUser(Json::Child(Call("get-user", {{"userId", userId}}), "user"));
    }

    User Session::Register(const std::string &userId, const std::string &password, const RegisterOptions &options) const {
        const boost::json::object payload{
                {"userId", userId},
                {"password", password},
                {"email", options.email},
                {"accountId", options.accountId.empty() ? _options.accountId : options.accountId},
                {"region", options.region.empty() ? _options.region : options.region},
                {"isAdmin", options.isAdmin},
        };
        return ToUser(Json::Child(Call("register", payload), "user"));
    }

    void Session::DeleteUser(const std::string &userId) const {
        std::ignore = Call("delete-user", {{"userId", userId}});
    }

    void Session::ChangePassword(const std::string &newPassword, const std::string &oldPassword,
                                 const std::string &userId) const {

        // userId empty is what asks for "mine", so it is sent as it came rather than filled in with
        // UserId() here: naming yourself and naming nobody are the same request to the server, and
        // filling it in would make a session whose token outlived a rename ask about the old name.
        const boost::json::object payload{
                {"userId", userId},
                {"oldPassword", oldPassword},
                {"newPassword", newPassword},
        };
        std::ignore = Call("change-password", payload);
    }

    User Session::ChangeEmail(const std::string &userId, const std::string &email) const {
        const boost::json::object payload{{"userId", userId}, {"email", email}};
        return ToUser(Json::Child(Call("change-email", payload), "user"));
    }

    MyAccounts Session::ListMyAccounts() const {
        return ToMyAccounts(Call("list-my-accounts"));
    }

    LoginResult Session::RefreshSession() const {
        // Read rather than adopted: this object's token is left as it is, because swapping it is a
        // decision about the session rather than something a call that reads should take.
        return ToLoginResult(Call("refresh-session"));
    }

    User Session::ChangeUserId(const std::string &userId, const std::string &newUserId) const {
        const boost::json::object payload{{"userId", userId}, {"newUserId", newUserId}};
        return ToUser(Json::Child(Call("change-userid", payload), "user"));
    }

    CopyUserResult Session::CopyUser(const std::string &userId, const std::string &newUserId, const std::string &password,
                                     const std::string &email) const {
        const boost::json::object payload{{"userId", userId}, {"newUserId", newUserId}, {"password", password}, {"email", email}};
        return ToCopyUserResult(Call("copy-user", payload));
    }

    // -- namespace scoping ----------------------------------------------------------------------

    void Session::ChangeNamespace(const std::string &nameSpace) {
        std::ignore = Call("change-namespace", {{"namespace", nameSpace}});
        _options.nameSpace = nameSpace;
        if (_options.cache) Credentials::UpdateNamespace(_options.baseUrl, nameSpace);
    }

    // -- access keys ----------------------------------------------------------------------------

    CreateAccessKeyResult Session::CreateAccessKey() const {
        return ToCreateAccessKeyResult(Call("create-access-key"));
    }

    std::vector<AccessKey> Session::ListAccessKeys() const {
        std::vector<AccessKey> keys;
        for (const auto &document: Json::Documents(Call("list-access-keys"), "accessKeys")) {
            keys.push_back(ToAccessKey(document));
        }
        return keys;
    }

    void Session::DeleteAccessKey(const std::string &accessKeyId) const {
        std::ignore = Call("delete-access-key", {{"accessKeyId", accessKeyId}});
    }

    // -- user groups ----------------------------------------------------------------------------

    UserGroup Session::CreateUserGroup(const std::string &name, const std::string &description) const {
        return ToUserGroup(Json::Child(Call("create-user-group", {{"name", name}, {"description", description}}), "userGroup"));
    }

    Page<UserGroup> Session::ListUserGroups(const ListOptions &options) const {
        return ToPage<UserGroup>(Call("list-user-groups", ListPayload(options, "name")), "userGroups", ToUserGroup);
    }

    UserGroup Session::GetUserGroup(const std::string &nameOrErn) const {
        // Sent as whichever of the two it is: a name put in the ERN field would simply not be
        // found, the same way GetBucket() tells them apart.
        const boost::json::object payload = nameOrErn.starts_with("ern:")
                                                    ? boost::json::object{{"ern", nameOrErn}}
                                                    : boost::json::object{{"name", nameOrErn}};
        return ToUserGroup(Json::Child(Call("get-user-group", payload), "userGroup"));
    }

    CopyUserGroupResult Session::CopyUserGroup(const std::string &nameOrErn, const std::string &newName) const {
        // One field for either, unlike get-user-group: the server tells a name from an ERN here.
        return ToCopyUserGroupResult(Call("copy-user-group", {{"name", nameOrErn}, {"newName", newName}}));
    }

    void Session::AddUserToUserGroup(const std::string &userGroup, const std::string &user) const {
        std::ignore = Call("user-group-add-user", {{"userGroup", userGroup}, {"user", user}});
    }

    void Session::RemoveUserFromUserGroup(const std::string &userGroup, const std::string &user) const {
        std::ignore = Call("user-group-remove-user", {{"userGroup", userGroup}, {"user", user}});
    }

    void Session::DeleteUserGroup(const std::string &name) const {
        std::ignore = Call("delete-user-group", {{"name", name}});
    }

    // -- accounts -------------------------------------------------------------------------------

    Account Session::CreateAccount(const std::string &accountId, const std::string &name, const std::string &description) const {
        const boost::json::object payload{{"accountId", accountId}, {"name", name}, {"description", description}};
        return ToAccount(Json::Child(Call("create-account", payload), "account"));
    }

    Page<Account> Session::ListAccounts(const ListOptions &options) const {
        return ToPage<Account>(Call("list-accounts", ListPayload(options, "accountId")), "accounts", ToAccount);
    }

    Account Session::GetAccount(const std::string &accountIdOrErn) const {
        // Sent as whichever of the two it is: an account ID put in the ERN field would simply not
        // be found, the same way GetBucket() tells them apart.
        const boost::json::object payload = accountIdOrErn.starts_with("ern:")
                                                    ? boost::json::object{{"ern", accountIdOrErn}}
                                                    : boost::json::object{{"accountId", accountIdOrErn}};
        return ToAccount(Json::Child(Call("get-account", payload), "account"));
    }

    void Session::DeleteAccount(const std::string &accountId) const {
        std::ignore = Call("delete-account", {{"accountId", accountId}});
    }

    // -- namespaces -----------------------------------------------------------------------------

    // "EAM::Namespace" rather than "Namespace" inside these two: within Session the latter is the
    // accessor of the same name, which hides the type.
    EAM::Namespace Session::CreateNamespace(const std::string &accountId, const std::string &name, const std::string &description) const {
        const boost::json::object payload{{"accountId", accountId}, {"name", name}, {"description", description}};
        return ToNamespace(Json::Child(Call("create-namespace", payload), "namespace"));
    }

    Page<EAM::Namespace> Session::ListNamespaces(const std::string &accountId, const ListOptions &options) const {
        auto payload = ListPayload(options, "name");
        payload["accountId"] = accountId;
        return ToPage<EAM::Namespace>(Call("list-namespaces", payload), "namespaces", ToNamespace);
    }

    EAM::Namespace Session::GetNamespace(const std::string &accountId, const std::string &name) const {
        return ToNamespace(Json::Child(Call("get-namespace", {{"accountId", accountId}, {"name", name}}), "namespace"));
    }

    EAM::Namespace Session::GetNamespace(const std::string &ern) const {
        return ToNamespace(Json::Child(Call("get-namespace", {{"ern", ern}}), "namespace"));
    }

    void Session::DeleteNamespace(const std::string &accountId, const std::string &name) const {
        std::ignore = Call("delete-namespace", {{"accountId", accountId}, {"name", name}});
    }

    // -- roles and grants -----------------------------------------------------------------------

    Role Session::CreateRole(const std::string &name, const std::vector<std::string> &permissions,
                             const std::string &description) const {

        const boost::json::object payload{
                {"name", name},
                {"description", description},
                {"permissions", boost::json::value_from(permissions)},
        };
        return ToRole(Json::Child(Call("create-role", payload), "role"));
    }

    Role Session::UpdateRole(const std::string &name, const std::vector<std::string> &permissions,
                             const std::string &description) const {

        // Permissions are sent whatever they are, because the server replaces rather than merges:
        // this is the only call that can narrow a role, and a set left out of the request would be
        // read as an empty one and refused rather than as "leave them alone".
        const boost::json::object payload{
                {"name", name},
                {"description", description},
                {"permissions", boost::json::value_from(permissions)},
        };
        return ToRole(Json::Child(Call("update-role", payload), "role"));
    }

    Role Session::GetRole(const std::string &name) const {
        return ToRole(Json::Child(Call("get-role", {{"name", name}}), "role"));
    }

    Page<Role> Session::ListRoles(const ListOptions &options, const bool includeBuiltin) const {
        auto payload = ListPayload(options, "name");
        payload["includeBuiltin"] = includeBuiltin;
        return ToPage<Role>(Call("list-roles", payload), "roles", ToRole);
    }

    void Session::DeleteRole(const std::string &name) const {
        std::ignore = Call("delete-role", {{"name", name}});
    }

    Grant Session::GrantRole(const std::string &role, const std::string &principal, const GrantOptions &options) const {

        const boost::json::object payload{
                {"role", role},
                {"principal", principal},
                {"accountId", options.accountId},
                {"namespaces", boost::json::value_from(options.namespaces)},
                {"resources", boost::json::value_from(options.resources)},
        };
        return ToGrant(Json::Child(Call("grant-role", payload), "grant"));
    }

    void Session::RevokeRole(const std::string &grantId) const {
        std::ignore = Call("revoke-role", {{"grantId", grantId}});
    }

    Page<Grant> Session::ListGrants(const ListGrantsOptions &options) const {
        const boost::json::object payload{
                {"principal", options.principal},
                {"role", options.role},
                {"accountId", options.accountId},
                {"pageSize", options.pageSize},
                {"pageIndex", options.pageIndex},
                {"sortColumn", options.sortColumn.empty() ? "principal" : options.sortColumn},
                {"sortDirection", options.sortDirection.empty() ? "asc" : options.sortDirection},
        };
        return ToPage<Grant>(Call("list-grants", payload), "grants", ToGrant);
    }

    PermissionCheck Session::CheckPermission(const std::string &userId, const std::string &target, const std::string &action,
                                             const std::string &nameSpace, const std::string &resourceErn) const {

        const boost::json::object payload{
                {"userId", userId},
                {"target", target},
                {"action", action},
                {"namespace", nameSpace},
                {"resourceErn", resourceErn},
        };
        const auto answer = Call("check-permission", payload);

        return {.allowed = Json::Flag(answer, "allowed"),
                .reason = Json::Text(answer, "reason"),
                .role = Json::Text(answer, "role")};
    }

    boost::json::object Session::ListPermissions() const {
        return Call("list-permissions");
    }

    // -- monitoring -----------------------------------------------------------------------------

    boost::json::object Session::Metrics() const {
        return Call("get-metrics");
    }

    // -- transport ------------------------------------------------------------------------------

    boost::json::object Session::Call(const std::string &action, const boost::json::object &payload) const {

        const auto request = NewRequest(std::string(Target), action, boost::json::serialize(payload));
        const auto response = _client.Send(std::string(Target), action, request);

        if (!response.IsSuccess()) throw ServiceError(std::string(Target), action, response.statusCode, response.body);

        const auto parsed = response.Json();
        // A response that is not an object still says something - an action answering with a bare
        // array or number should reach a caller rather than be flattened into nothing.
        if (parsed.is_object()) return parsed.as_object();
        return parsed.is_null() ? boost::json::object{} : boost::json::object{{"result", parsed}};
    }

    Request Session::NewRequest(const std::string &target, const std::string &action, const std::string &body) const {
        Request request = _client.NewRequest(target, action, body);
        ApplyRoutingHeaders(request);
        Authenticate(request, target);
        return request;
    }

    // -- internals ------------------------------------------------------------------------------

    void Session::ApplyRoutingHeaders(Request &request) const {
        // Set unconditionally, empty value included: both schemes sign a fixed list of header
        // names and canonicalize an absent header as empty, so sending the header with an empty
        // value and omitting it produce the same signature - but only sending it always keeps the
        // request the server receives identical to the one that was signed here.
        request.set("x-euclid-region", _options.region);
        request.set("x-euclid-account-id", _options.accountId);
        request.set("x-euclid-user-id", _options.userId);
        // Not covered by either signature scheme, deliberately and in every SDK: a namespace scopes
        // what a request may touch, and the server checks it against the caller's grants rather
        // than against the signature.
        if (!_options.nameSpace.empty()) request.set("x-euclid-namespace", _options.nameSpace);
    }

    void Session::Authenticate(Request &request, const std::string &target) const {
        if (ShouldSign()) {
            _options.signingScheme->Sign(request, _options.accessKeyId, _options.secretAccessKey, _options.region, target);
        } else {
            ApplyBearerToken(request);
        }
    }

    void Session::ApplyBearerToken(Request &request) const {
        request.set(http::field::authorization, "Bearer " + CurrentToken());
    }

    bool Session::AlwaysSigns() const { return _options.auth == AuthMode::Signature; }

    bool Session::ShouldSign() const {

        const bool hasKey = !_options.accessKeyId.empty() && !_options.secretAccessKey.empty();

        switch (_options.auth) {
            case AuthMode::Bearer:
                return false;
            case AuthMode::Signature:
                if (!hasKey) {
                    throw EuclidError("AuthMode::Signature was requested but this session has no access key - "
                                      "the login returned none, so there is nothing to sign with");
                }
                return true;
            case AuthMode::Auto:
            default:
                return hasKey;
        }
    }

}// namespace Euclid::CDK::EAM
