/* An OPC UA server, a SinelaboreRT example */

/* Command line options: -Trace -p ssc -l cx -o ../generated/ opcua_server.xml   */
/* This file is generated from opcua_server.xml - do not edit manually  */
/* Generated on: Thu Dec 31 07:51:23 CET 2026 / 8.7 */


#include "opcua_ext.h"
#include "opcua.h"
#include "opcua_trace.h"
#include "connection.h"
#include "sessions.h"
#include "attributes.h"
#include "certificate.h"
#include "security.h"
#include "writing.h"
#include "server.h"
#include "device.h"
#include "userhandling.h"
#include "monitoring.h"
#include "subscriptions.h"


/* user defined functions */
void startConnection(OPCUA_INSTANCEDATA_T * const instanceVar)
 {
		instanceVar->wanted = HEADER_SIZE;
	instanceVar->request.count = 0U;
	instanceVar->channelId = 0U;
	instanceVar->tokenId = 0U;
	instanceVar->previousToken = 0U;
	instanceVar->sequenceKnown = false;
	instanceVar->sendSequence = 0U;
	endSecurity(&instanceVar->security);
}


VERDICT_T refuse(OPCUA_INSTANCEDATA_T * const instanceVar, uint32_t status)
 {
		instanceVar->error = status;
	return Refused;
}


VERDICT_T fault(OPCUA_INSTANCEDATA_T * const instanceVar, uint32_t status)
 {
		instanceVar->error = status;
	return Faulted;
}


OPCUA_EVENT_T nextMessage(OPCUA_INSTANCEDATA_T * const instanceVar)
{
	uint32_t size = 0U;

	OPCUA_EVENT_T nextMessage_result;

	opcuaTraceActivity(instanceVar->inst_id, 0U);
	if (instanceVar->request.count < instanceVar->wanted) {
		opcuaTraceActivity(instanceVar->inst_id, 1U);
		opcuaTraceActivity(instanceVar->inst_id, 14U);
		nextMessage_result = OPCUA_NO_MSG;
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 2U);
		if (instanceVar->wanted == HEADER_SIZE) {
			opcuaTraceActivity(instanceVar->inst_id, 3U);
			instanceVar->request.bad = false;
			instanceVar->request.size = HEADER_SIZE;
			instanceVar->request.at = 4U;
			size = getU32(&instanceVar->request);
			if (!isKnownType(&instanceVar->request)) {
				opcuaTraceActivity(instanceVar->inst_id, 5U);
				instanceVar->error = BadTcpMessageTypeInvalid;
				opcuaTraceActivity(instanceVar->inst_id, 14U);
				nextMessage_result = evInvalid;
			} else {
				opcuaTraceActivity(instanceVar->inst_id, 6U);
				if (size > BUFFER_SIZE) {
					opcuaTraceActivity(instanceVar->inst_id, 7U);
					instanceVar->error = BadTcpMessageTooLarge;
					opcuaTraceActivity(instanceVar->inst_id, 14U);
					nextMessage_result = evInvalid;
				} else if (size <= HEADER_SIZE) {
					opcuaTraceActivity(instanceVar->inst_id, 8U);
					instanceVar->error = BadDecodingError;
					opcuaTraceActivity(instanceVar->inst_id, 14U);
					nextMessage_result = evInvalid;
				} else {
					opcuaTraceActivity(instanceVar->inst_id, 9U);
					instanceVar->wanted = size;
					opcuaTraceActivity(instanceVar->inst_id, 14U);
					nextMessage_result = OPCUA_NO_MSG;
				}
			}
		} else {
			opcuaTraceActivity(instanceVar->inst_id, 4U);
			instanceVar->request.size = instanceVar->request.count;
			instanceVar->request.at = HEADER_SIZE;
			instanceVar->request.count = 0U;
			instanceVar->wanted = HEADER_SIZE;
			if (isType(&instanceVar->request, "HEL")) {
				opcuaTraceActivity(instanceVar->inst_id, 10U);
				opcuaTraceActivity(instanceVar->inst_id, 14U);
				nextMessage_result = evHello;
			} else if (isType(&instanceVar->request, "OPN")) {
				opcuaTraceActivity(instanceVar->inst_id, 11U);
				opcuaTraceActivity(instanceVar->inst_id, 14U);
				nextMessage_result = evOpen;
			} else if (isType(&instanceVar->request, "CLO")) {
				opcuaTraceActivity(instanceVar->inst_id, 12U);
				opcuaTraceActivity(instanceVar->inst_id, 14U);
				nextMessage_result = evClose;
			} else {
				opcuaTraceActivity(instanceVar->inst_id, 13U);
				opcuaTraceActivity(instanceVar->inst_id, 14U);
				nextMessage_result = evMessage;
			}
		}
	}
	return nextMessage_result;
}


VERDICT_T checkHello(OPCUA_INSTANCEDATA_T * const instanceVar)
{
	uint32_t clientReceives = 0U;
	uint32_t clientSends = 0U;
	bool urlValid = false;

	VERDICT_T checkHello_result;

	opcuaTraceActivity(instanceVar->inst_id, 15U);
	instanceVar->clientVersion = getU32(&instanceVar->request);
	clientReceives = getU32(&instanceVar->request);
	clientSends = getU32(&instanceVar->request);
	(void)getU32(&instanceVar->request); /* the largest message and the most chunks: ours always fit */
	(void)getU32(&instanceVar->request);
	urlValid = getEndpointUrl(&instanceVar->request);
	if (instanceVar->request.bad) {
		opcuaTraceActivity(instanceVar->inst_id, 16U);
		opcuaTraceActivity(instanceVar->inst_id, 22U);
		checkHello_result = refuse(instanceVar, BadDecodingError);
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 17U);
		if (!urlValid) {
			opcuaTraceActivity(instanceVar->inst_id, 18U);
			opcuaTraceActivity(instanceVar->inst_id, 22U);
			checkHello_result = refuse(instanceVar, BadTcpEndpointUrlInvalid);
		} else {
			opcuaTraceActivity(instanceVar->inst_id, 19U);
			if (clientReceives < BUFFER_SIZE_MIN || clientSends < BUFFER_SIZE_MIN) {
				opcuaTraceActivity(instanceVar->inst_id, 20U);
				opcuaTraceActivity(instanceVar->inst_id, 22U);
				checkHello_result = refuse(instanceVar, BadTcpMessageTooLarge);
			} else {
				opcuaTraceActivity(instanceVar->inst_id, 21U);
				instanceVar->receiveSize = clientSends < BUFFER_SIZE ? clientSends : BUFFER_SIZE;
				instanceVar->sendSize = clientReceives < BUFFER_SIZE ? clientReceives : BUFFER_SIZE;
				opcuaTraceActivity(instanceVar->inst_id, 22U);
				checkHello_result = Accepted;
			}
		}
	}
	return checkHello_result;
}


VERDICT_T checkOpen(OPCUA_INSTANCEDATA_T * const instanceVar)
{
	uint32_t id = 0U;
	SECURITY_HEADER_T header = {POLICY_NONE, NULL, 0U, NULL, 0U};
	uint32_t problem = Good;
	bool nonceValid = false;
	bool inSequence = false;
	uint32_t type = 0U;
	uint32_t version = 0U;
	uint32_t requestType = 0U;
	uint32_t mode = 0U;

	VERDICT_T checkOpen_result;

	opcuaTraceActivity(instanceVar->inst_id, 23U);
	id = getU32(&instanceVar->request);
	getSecurityHeader(&instanceVar->request, &header);
	if (instanceVar->request.bad) {
		opcuaTraceActivity(instanceVar->inst_id, 24U);
		opcuaTraceActivity(instanceVar->inst_id, 42U);
		checkOpen_result = refuse(instanceVar, BadDecodingError);
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 25U);
		if (id != instanceVar->channelId) {
			opcuaTraceActivity(instanceVar->inst_id, 26U);
			opcuaTraceActivity(instanceVar->inst_id, 42U);
			checkOpen_result = refuse(instanceVar, BadTcpSecureChannelUnknown);
		} else {
			opcuaTraceActivity(instanceVar->inst_id, 27U);
			problem = unlockOpen(instanceVar, &header);
			if (problem != Good) {
				opcuaTraceActivity(instanceVar->inst_id, 28U);
				opcuaTraceActivity(instanceVar->inst_id, 42U);
				checkOpen_result = refuse(instanceVar, problem);
			} else {
				opcuaTraceActivity(instanceVar->inst_id, 29U);
				inSequence = checkSequence(instanceVar);
				if (!inSequence) {
					opcuaTraceActivity(instanceVar->inst_id, 30U);
					opcuaTraceActivity(instanceVar->inst_id, 42U);
					checkOpen_result = refuse(instanceVar, BadSecurityChecksFailed);
				} else {
					opcuaTraceActivity(instanceVar->inst_id, 31U);
					type = getTypeId(&instanceVar->request);
					instanceVar->requestHandle = getRequestHeader(&instanceVar->request, &instanceVar->authToken, &instanceVar->patience);
					version = getU32(&instanceVar->request);
					requestType = getU32(&instanceVar->request);
					mode = getU32(&instanceVar->request);
					nonceValid = getOpenNonce(&instanceVar->request, &instanceVar->security) || !instanceVar->security.on; /* no meaning without encryption */
					instanceVar->lifetime = getU32(&instanceVar->request);
					if (instanceVar->request.bad || type != OPEN_REQUEST) {
						opcuaTraceActivity(instanceVar->inst_id, 32U);
						opcuaTraceActivity(instanceVar->inst_id, 42U);
						checkOpen_result = fault(instanceVar, BadDecodingError);
					} else {
						opcuaTraceActivity(instanceVar->inst_id, 33U);
						if (version != instanceVar->clientVersion) {
							opcuaTraceActivity(instanceVar->inst_id, 34U);
							opcuaTraceActivity(instanceVar->inst_id, 42U);
							checkOpen_result = refuse(instanceVar, BadProtocolVersionUnsupported);
						} else {
							opcuaTraceActivity(instanceVar->inst_id, 35U);
							if (requestType != (instanceVar->channelId == 0U ? TOKEN_ISSUE : TOKEN_RENEW)) {
								opcuaTraceActivity(instanceVar->inst_id, 36U);
								opcuaTraceActivity(instanceVar->inst_id, 42U);
								checkOpen_result = fault(instanceVar, BadRequestTypeInvalid);
							} else {
								opcuaTraceActivity(instanceVar->inst_id, 37U);
								if (mode != (instanceVar->security.on ? MODE_SIGN_AND_ENCRYPT : MODE_NONE)) {
									opcuaTraceActivity(instanceVar->inst_id, 38U);
									opcuaTraceActivity(instanceVar->inst_id, 42U);
									checkOpen_result = fault(instanceVar, BadSecurityModeRejected);
								} else {
									opcuaTraceActivity(instanceVar->inst_id, 39U);
									if (!nonceValid) {
										opcuaTraceActivity(instanceVar->inst_id, 40U);
										opcuaTraceActivity(instanceVar->inst_id, 42U);
										checkOpen_result = fault(instanceVar, BadNonceInvalid);
									} else {
										opcuaTraceActivity(instanceVar->inst_id, 41U);
										opcuaTraceActivity(instanceVar->inst_id, 42U);
										checkOpen_result = Accepted;
									}
								}
							}
						}
					}
				}
			}
		}
	}
	return checkOpen_result;
}


uint32_t unlockOpen(OPCUA_INSTANCEDATA_T * const instanceVar, const SECURITY_HEADER_T * header)
{
	uint32_t problem = Good;
	bool opened = false;

	uint32_t unlockOpen_result;

	opcuaTraceActivity(instanceVar->inst_id, 43U);
	if (instanceVar->channelId != 0U && (header->policy != POLICY_NONE) != instanceVar->security.on) {
		opcuaTraceActivity(instanceVar->inst_id, 44U);
		opcuaTraceActivity(instanceVar->inst_id, 60U);
		unlockOpen_result = BadSecurityPolicyRejected;
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 45U);
		if (header->policy == POLICY_NONE) {
			opcuaTraceActivity(instanceVar->inst_id, 46U);
			opcuaTraceActivity(instanceVar->inst_id, 60U);
			unlockOpen_result = Good;
		} else {
			opcuaTraceActivity(instanceVar->inst_id, 47U);
			if (header->policy == POLICY_OTHER || !isEncryptionRequired()) {
				opcuaTraceActivity(instanceVar->inst_id, 48U);
				opcuaTraceActivity(instanceVar->inst_id, 60U);
				unlockOpen_result = BadSecurityPolicyRejected;
			} else {
				opcuaTraceActivity(instanceVar->inst_id, 49U);
				if (instanceVar->channelId == 0U && instanceVar->sendSize < BUFFER_SIZE) {
					opcuaTraceActivity(instanceVar->inst_id, 50U);
					opcuaTraceActivity(instanceVar->inst_id, 60U);
					unlockOpen_result = BadTcpMessageTooLarge;
				} else {
					opcuaTraceActivity(instanceVar->inst_id, 51U);
					if (!isOurThumbprint(header)) {
						opcuaTraceActivity(instanceVar->inst_id, 52U);
						opcuaTraceActivity(instanceVar->inst_id, 60U);
						unlockOpen_result = BadCertificateInvalid;
					} else {
						opcuaTraceActivity(instanceVar->inst_id, 53U);
						if (instanceVar->channelId != 0U && !isSameClient(&instanceVar->security, header->certificate, header->certificateLength)) {
							opcuaTraceActivity(instanceVar->inst_id, 54U);
							opcuaTraceActivity(instanceVar->inst_id, 60U);
							unlockOpen_result = refuseMessage();
						} else {
							opcuaTraceActivity(instanceVar->inst_id, 55U);
							problem = admitClient(&instanceVar->security, header);
							if (problem != Good) {
								opcuaTraceActivity(instanceVar->inst_id, 56U);
								opcuaTraceActivity(instanceVar->inst_id, 60U);
								unlockOpen_result = refuseClient(header, problem);
							} else {
								opcuaTraceActivity(instanceVar->inst_id, 57U);
								opened = openAsymmetric(&instanceVar->request, ownKey(), &instanceVar->security.client);
								if (!opened) {
									opcuaTraceActivity(instanceVar->inst_id, 58U);
									opcuaTraceActivity(instanceVar->inst_id, 60U);
									unlockOpen_result = refuseMessage();
								} else {
									opcuaTraceActivity(instanceVar->inst_id, 59U);
									startSecurity(&instanceVar->security, header);
									opcuaTraceActivity(instanceVar->inst_id, 60U);
									unlockOpen_result = Good;
								}
							}
						}
					}
				}
			}
		}
	}
	return unlockOpen_result;
}


VERDICT_T checkMessage(OPCUA_INSTANCEDATA_T * const instanceVar)
{
	uint32_t id = 0U;
	uint32_t token = 0U;
	bool tokenValid = false;
	bool opened = false;
	bool inSequence = false;

	VERDICT_T checkMessage_result;

	opcuaTraceActivity(instanceVar->inst_id, 61U);
	id = getU32(&instanceVar->request);
	token = getU32(&instanceVar->request);
	if (instanceVar->request.bad) {
		opcuaTraceActivity(instanceVar->inst_id, 62U);
		opcuaTraceActivity(instanceVar->inst_id, 78U);
		checkMessage_result = refuse(instanceVar, BadDecodingError);
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 63U);
		if (id != instanceVar->channelId) {
			opcuaTraceActivity(instanceVar->inst_id, 64U);
			opcuaTraceActivity(instanceVar->inst_id, 78U);
			checkMessage_result = refuse(instanceVar, BadTcpSecureChannelUnknown);
		} else {
			opcuaTraceActivity(instanceVar->inst_id, 65U);
			tokenValid = checkToken(instanceVar, token);
			if (!tokenValid) {
				opcuaTraceActivity(instanceVar->inst_id, 66U);
				opcuaTraceActivity(instanceVar->inst_id, 78U);
				checkMessage_result = refuse(instanceVar, BadSecureChannelTokenUnknown);
			} else {
				opcuaTraceActivity(instanceVar->inst_id, 67U);
				opened = !instanceVar->security.on || openSymmetric(&instanceVar->request, token == instanceVar->tokenId ? &instanceVar->security.receive : &instanceVar->security.previousReceive);
				if (!opened) {
					opcuaTraceActivity(instanceVar->inst_id, 68U);
					opcuaTraceActivity(instanceVar->inst_id, 78U);
					checkMessage_result = refuse(instanceVar, refuseMessage());
				} else {
					opcuaTraceActivity(instanceVar->inst_id, 69U);
					if (token == instanceVar->tokenId) {
						instanceVar->previousToken = 0U;
					}
					inSequence = checkSequence(instanceVar);
					if (!inSequence) {
						opcuaTraceActivity(instanceVar->inst_id, 70U);
						opcuaTraceActivity(instanceVar->inst_id, 78U);
						checkMessage_result = refuse(instanceVar, BadSecurityChecksFailed);
					} else {
						opcuaTraceActivity(instanceVar->inst_id, 71U);
						if (instanceVar->request.bytes[3] == 'A') {
							opcuaTraceActivity(instanceVar->inst_id, 72U);
							opcuaTraceActivity(instanceVar->inst_id, 78U);
							checkMessage_result = Ignored;
						} else {
							opcuaTraceActivity(instanceVar->inst_id, 73U);
							if (instanceVar->request.bytes[3] == 'C') {
								opcuaTraceActivity(instanceVar->inst_id, 74U);
								opcuaTraceActivity(instanceVar->inst_id, 78U);
								checkMessage_result = refuse(instanceVar, BadRequestTooLarge);
							} else {
								opcuaTraceActivity(instanceVar->inst_id, 75U);
								instanceVar->service = getTypeId(&instanceVar->request);
								instanceVar->requestHandle = getRequestHeader(&instanceVar->request, &instanceVar->authToken, &instanceVar->patience);
								if (instanceVar->request.bad) {
									opcuaTraceActivity(instanceVar->inst_id, 76U);
									opcuaTraceActivity(instanceVar->inst_id, 78U);
									checkMessage_result = fault(instanceVar, BadDecodingError);
								} else {
									opcuaTraceActivity(instanceVar->inst_id, 77U);
									opcuaTraceActivity(instanceVar->inst_id, 78U);
									checkMessage_result = Accepted;
								}
							}
						}
					}
				}
			}
		}
	}
	return checkMessage_result;
}


bool checkToken(OPCUA_INSTANCEDATA_T * const instanceVar, uint32_t token)
{
	bool checkToken_result;

	opcuaTraceActivity(instanceVar->inst_id, 79U);
	if (token == instanceVar->tokenId) {
		opcuaTraceActivity(instanceVar->inst_id, 80U);
		opcuaTraceActivity(instanceVar->inst_id, 83U);
		checkToken_result = !isOver(instanceVar->tokenExpires);
	} else if (instanceVar->previousToken != 0U && token == instanceVar->previousToken) {
		opcuaTraceActivity(instanceVar->inst_id, 81U);
		opcuaTraceActivity(instanceVar->inst_id, 83U);
		checkToken_result = !isOver(instanceVar->previousExpires);
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 82U);
		opcuaTraceActivity(instanceVar->inst_id, 83U);
		checkToken_result = false;
	}
	return checkToken_result;
}


bool checkSequence(OPCUA_INSTANCEDATA_T * const instanceVar)
{
	uint32_t number = 0U;

	bool checkSequence_result;

	opcuaTraceActivity(instanceVar->inst_id, 84U);
	number = getU32(&instanceVar->request);
	instanceVar->requestId = getU32(&instanceVar->request);
	if (instanceVar->sequenceKnown && number != instanceVar->receiveSequence + 1U && !(instanceVar->receiveSequence > SEQUENCE_WRAP && number < 1024U)) {
		opcuaTraceActivity(instanceVar->inst_id, 85U);
		opcuaTraceActivity(instanceVar->inst_id, 87U);
		checkSequence_result = false;
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 86U);
		instanceVar->receiveSequence = number;
		instanceVar->sequenceKnown = true;
		opcuaTraceActivity(instanceVar->inst_id, 87U);
		checkSequence_result = !instanceVar->request.bad;
	}
	return checkSequence_result;
}


void grantToken(OPCUA_INSTANCEDATA_T * const instanceVar)
{
	opcuaTraceActivity(instanceVar->inst_id, 88U);
	if (instanceVar->channelId == 0U) {
		opcuaTraceActivity(instanceVar->inst_id, 89U);
		instanceVar->channelId = newChannelId();
		if (instanceVar->security.on) {
			instanceVar->sendSize -= SEAL_SIZE; /* a message grows by so much */
		}
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 90U);
		instanceVar->previousToken = instanceVar->tokenId;
		instanceVar->previousExpires = instanceVar->tokenExpires;
	}
	instanceVar->tokenId++;
	if (instanceVar->lifetime == 0U || instanceVar->lifetime > LIFETIME_MAX) {
		instanceVar->lifetime = LIFETIME_MAX;
	} else if (instanceVar->lifetime < LIFETIME_MIN) {
		instanceVar->lifetime = LIFETIME_MIN;
	}
	instanceVar->tokenExpires = clockMs() + instanceVar->lifetime;
	instanceVar->channelLife = instanceVar->lifetime + instanceVar->lifetime / 4U;
	if (instanceVar->security.on) {
		renewKeys(&instanceVar->security);
	}
	opcuaTraceActivity(instanceVar->inst_id, 91U);
}


void sendAcknowledge(OPCUA_INSTANCEDATA_T * const instanceVar)
 {
		beginMessage(&instanceVar->reply, "ACK");
	putU32(&instanceVar->reply, PROTOCOL_VERSION);
	putU32(&instanceVar->reply, instanceVar->receiveSize);
	putU32(&instanceVar->reply, instanceVar->sendSize);
	putU32(&instanceVar->reply, instanceVar->receiveSize); /* the largest message: one chunk */
	putU32(&instanceVar->reply, 1U);
	endMessage(&instanceVar->reply);
	sendReply(instanceVar->inst_id, &instanceVar->reply);
}


void sendError(OPCUA_INSTANCEDATA_T * const instanceVar)
 {
		beginMessage(&instanceVar->reply, "ERR");
	putU32(&instanceVar->reply, instanceVar->error);
	putNullString(&instanceVar->reply); /* the reason: the code says it */
	endMessage(&instanceVar->reply);
	sendReply(instanceVar->inst_id, &instanceVar->reply);
}


void beginOpenReply(OPCUA_INSTANCEDATA_T * const instanceVar, uint32_t type, uint32_t result)
 {
		beginMessage(&instanceVar->reply, "OPN");
	putU32(&instanceVar->reply, instanceVar->channelId);
	putSecurityHeader(&instanceVar->reply, &instanceVar->security);
	putU32(&instanceVar->reply, nextSequence(&instanceVar->sendSequence));
	putU32(&instanceVar->reply, instanceVar->requestId);
	putTypeId(&instanceVar->reply, type);
	putResponseHeader(&instanceVar->reply, instanceVar->requestHandle, result);
}


void sendOpenResponse(OPCUA_INSTANCEDATA_T * const instanceVar)
 {
		beginOpenReply(instanceVar, OPEN_RESPONSE, Good);
	putU32(&instanceVar->reply, PROTOCOL_VERSION);
	putU32(&instanceVar->reply, instanceVar->channelId);
	putU32(&instanceVar->reply, instanceVar->tokenId);
	putNow(&instanceVar->reply);
	putU32(&instanceVar->reply, instanceVar->lifetime);
	if (instanceVar->security.on) {
		putNonce(&instanceVar->reply, &instanceVar->security.serverNonce);
	} else {
		putNullString(&instanceVar->reply);
	}
	finishOpenReply(instanceVar);
}


void finishOpenReply(OPCUA_INSTANCEDATA_T * const instanceVar)
 {
		endMessage(&instanceVar->reply);
	if (instanceVar->security.on) {
		sealAsymmetric(&instanceVar->reply, ownKey(), &instanceVar->security.client);
	}
	sendReply(instanceVar->inst_id, &instanceVar->reply);
}


void sendOpenFault(OPCUA_INSTANCEDATA_T * const instanceVar)
 {
		beginOpenReply(instanceVar, SERVICE_FAULT, instanceVar->error);
	finishOpenReply(instanceVar);
}


void beginReply(OPCUA_INSTANCEDATA_T * const instanceVar, uint32_t type, uint32_t result)
 {
		beginMessage(&instanceVar->reply, "MSG");
	putU32(&instanceVar->reply, instanceVar->channelId);
	putU32(&instanceVar->reply, instanceVar->previousToken != 0U ? instanceVar->previousToken : instanceVar->tokenId);
	putU32(&instanceVar->reply, 0U); /* the sequence number: when it is sent */
	putU32(&instanceVar->reply, instanceVar->requestId);
	putTypeId(&instanceVar->reply, type);
	putResponseHeader(&instanceVar->reply, instanceVar->requestHandle, result);
}


void sendFault(OPCUA_INSTANCEDATA_T * const instanceVar, uint32_t status)
 {
		beginReply(instanceVar, SERVICE_FAULT, status);
	finishReply(instanceVar);
}


void finishReply(OPCUA_INSTANCEDATA_T * const instanceVar)
 {
		setU32(&instanceVar->reply, SEQUENCE_AT, nextSequence(&instanceVar->sendSequence)); /* only now: a reply begun may be given up */
	endMessage(&instanceVar->reply);
	if (instanceVar->security.on) {
		sealSymmetric(&instanceVar->reply, instanceVar->previousToken != 0U ? &instanceVar->security.previousSend : &instanceVar->security.send);
	}
	sendReply(instanceVar->inst_id, &instanceVar->reply);
}


void handleService(OPCUA_INSTANCEDATA_T * const instanceVar)
{
	uint32_t problem = Good;
	SESSION_INSTANCEDATA_T *s = NULL;

	opcuaTraceActivity(instanceVar->inst_id, 92U);
	if (instanceVar->service == GET_ENDPOINTS_REQUEST) {
		opcuaTraceActivity(instanceVar->inst_id, 93U);
		problem = getEndpoints(instanceVar);
	} else if (instanceVar->service == CREATE_SESSION_REQUEST) {
		opcuaTraceActivity(instanceVar->inst_id, 94U);
		problem = createSession(instanceVar);
	} else if (instanceVar->service == ACTIVATE_SESSION_REQUEST) {
		opcuaTraceActivity(instanceVar->inst_id, 95U);
		problem = activateSession(instanceVar);
	} else if (instanceVar->service == CLOSE_SESSION_REQUEST) {
		opcuaTraceActivity(instanceVar->inst_id, 96U);
		problem = closeSession(instanceVar);
	} else if (instanceVar->service == BROWSE_REQUEST) {
		opcuaTraceActivity(instanceVar->inst_id, 97U);
		problem = browse(instanceVar);
	} else if (instanceVar->service == BROWSE_NEXT_REQUEST) {
		opcuaTraceActivity(instanceVar->inst_id, 98U);
		problem = browseNext(instanceVar);
	} else if (instanceVar->service == READ_REQUEST) {
		opcuaTraceActivity(instanceVar->inst_id, 99U);
		problem = readValues(instanceVar);
	} else if (instanceVar->service == WRITE_REQUEST) {
		opcuaTraceActivity(instanceVar->inst_id, 100U);
		problem = writeValues(instanceVar);
	} else if (instanceVar->service == FIND_SERVERS_REQUEST) {
		opcuaTraceActivity(instanceVar->inst_id, 101U);
		problem = findServers(instanceVar);
	} else if (instanceVar->service == TRANSLATE_REQUEST) {
		opcuaTraceActivity(instanceVar->inst_id, 102U);
		problem = translatePaths(instanceVar);
	} else if (instanceVar->service == REGISTER_NODES_REQUEST) {
		opcuaTraceActivity(instanceVar->inst_id, 103U);
		problem = registerNodes(instanceVar);
	} else if (instanceVar->service == UNREGISTER_NODES_REQUEST) {
		opcuaTraceActivity(instanceVar->inst_id, 104U);
		problem = unregisterNodes(instanceVar);
	} else if (instanceVar->service == CREATE_SUBSCRIPTION_REQUEST) {
		opcuaTraceActivity(instanceVar->inst_id, 105U);
		problem = createSubscription(instanceVar);
	} else if (instanceVar->service == MODIFY_SUBSCRIPTION_REQUEST) {
		opcuaTraceActivity(instanceVar->inst_id, 106U);
		problem = modifySubscription(instanceVar);
	} else if (instanceVar->service == SET_PUBLISHING_MODE_REQUEST) {
		opcuaTraceActivity(instanceVar->inst_id, 107U);
		problem = setPublishingMode(instanceVar);
	} else if (instanceVar->service == PUBLISH_REQUEST) {
		opcuaTraceActivity(instanceVar->inst_id, 108U);
		problem = publish(instanceVar);
	} else if (instanceVar->service == REPUBLISH_REQUEST) {
		opcuaTraceActivity(instanceVar->inst_id, 109U);
		problem = republish(instanceVar);
	} else if (instanceVar->service == DELETE_SUBSCRIPTIONS_REQUEST) {
		opcuaTraceActivity(instanceVar->inst_id, 110U);
		problem = deleteSubscriptions(instanceVar);
	} else if (instanceVar->service == CREATE_ITEMS_REQUEST) {
		opcuaTraceActivity(instanceVar->inst_id, 111U);
		problem = createItems(instanceVar);
	} else if (instanceVar->service == MODIFY_ITEMS_REQUEST) {
		opcuaTraceActivity(instanceVar->inst_id, 112U);
		problem = modifyItems(instanceVar);
	} else if (instanceVar->service == SET_MONITORING_MODE_REQUEST) {
		opcuaTraceActivity(instanceVar->inst_id, 113U);
		problem = setMonitoringMode(instanceVar);
	} else if (instanceVar->service == DELETE_ITEMS_REQUEST) {
		opcuaTraceActivity(instanceVar->inst_id, 114U);
		problem = deleteItems(instanceVar);
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 115U);
		problem = otherService(instanceVar);
	}
	if (problem == LATER) {
		opcuaTraceActivity(instanceVar->inst_id, 116U);
	} else if (problem != Good) {
		opcuaTraceActivity(instanceVar->inst_id, 117U);
		sendFault(instanceVar, problem);
	} else if (instanceVar->reply.bad || instanceVar->reply.count > instanceVar->sendSize) {
		opcuaTraceActivity(instanceVar->inst_id, 118U);
		sendFault(instanceVar, BadResponseTooLarge);
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 119U);
		finishReply(instanceVar);
	}
	s = findSession(instanceVar->authToken);
	if (s != NULL && (instanceVar->service == PUBLISH_REQUEST || instanceVar->service == DELETE_SUBSCRIPTIONS_REQUEST)) {
		opcuaTraceActivity(instanceVar->inst_id, 120U);
		servePublish(s);
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 121U);
	}
	opcuaTraceActivity(instanceVar->inst_id, 122U);
}


uint32_t getEndpoints(OPCUA_INSTANCEDATA_T * const instanceVar)
{
	bool served = false;

	uint32_t getEndpoints_result;

	opcuaTraceActivity(instanceVar->inst_id, 123U);
	takeClientUrl(&instanceVar->request);
	skipStrings(&instanceVar->request); /* languages */
	served = getProfileUris(&instanceVar->request);
	if (instanceVar->request.bad) {
		opcuaTraceActivity(instanceVar->inst_id, 124U);
		opcuaTraceActivity(instanceVar->inst_id, 128U);
		getEndpoints_result = BadDecodingError;
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 125U);
		beginReply(instanceVar, GET_ENDPOINTS_RESPONSE, Good);
		if (served) {
			opcuaTraceActivity(instanceVar->inst_id, 126U);
			putEndpoints(&instanceVar->reply, true);
		} else {
			opcuaTraceActivity(instanceVar->inst_id, 127U);
			putU32(&instanceVar->reply, 0U);
		}
		opcuaTraceActivity(instanceVar->inst_id, 128U);
		getEndpoints_result = Good;
	}
	return getEndpoints_result;
}


uint32_t createSession(OPCUA_INSTANCEDATA_T * const instanceVar)
{
	CLIENT_T client = {NULL, 0U, NULL, 0U, NULL, 0U};
	uint32_t timeout = 0U;
	SESSION_INSTANCEDATA_T *s = NULL;

	uint32_t createSession_result;

	opcuaTraceActivity(instanceVar->inst_id, 129U);
	getClient(&instanceVar->request, &client);
	timeout = getDuration(&instanceVar->request);
	(void)getU32(&instanceVar->request); /* largest response */
	if (instanceVar->request.bad) {
		opcuaTraceActivity(instanceVar->inst_id, 130U);
		opcuaTraceActivity(instanceVar->inst_id, 142U);
		createSession_result = BadDecodingError;
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 131U);
		if (isEncryptionRequired() && !instanceVar->security.on) {
			opcuaTraceActivity(instanceVar->inst_id, 132U);
			opcuaTraceActivity(instanceVar->inst_id, 142U);
			createSession_result = BadSecurityModeInsufficient;
		} else {
			opcuaTraceActivity(instanceVar->inst_id, 133U);
			if ((instanceVar->security.on || client.nonceLength != 0U) && (client.nonceLength < NONCE_MIN || client.nonceLength > NONCE_MAX)) {
				opcuaTraceActivity(instanceVar->inst_id, 134U);
				opcuaTraceActivity(instanceVar->inst_id, 142U);
				createSession_result = BadNonceInvalid;
			} else {
				opcuaTraceActivity(instanceVar->inst_id, 135U);
				if (instanceVar->security.on && !isSameClient(&instanceVar->security, client.certificate, client.certificateLength)) {
					opcuaTraceActivity(instanceVar->inst_id, 136U);
					opcuaTraceActivity(instanceVar->inst_id, 142U);
					createSession_result = BadCertificateInvalid;
				} else {
					opcuaTraceActivity(instanceVar->inst_id, 137U);
					if (instanceVar->security.on && !isUriOfClient(&client)) {
						opcuaTraceActivity(instanceVar->inst_id, 138U);
						opcuaTraceActivity(instanceVar->inst_id, 142U);
						createSession_result = BadCertificateUriInvalid;
					} else {
						opcuaTraceActivity(instanceVar->inst_id, 139U);
						s = placeForSession();
						if (s == NULL) {
							opcuaTraceActivity(instanceVar->inst_id, 140U);
							opcuaTraceActivity(instanceVar->inst_id, 142U);
							createSession_result = BadTooManySessions;
						} else {
							opcuaTraceActivity(instanceVar->inst_id, 141U);
							s->channel = instanceVar->channelId;
							s->timeout = limitTimeout(timeout);
							s->token = newSessionToken();
							s->client = instanceVar->security.print;
							dispatchSession(s, evCreate);
							beginReply(instanceVar, CREATE_SESSION_RESPONSE, Good);
							putNodeId(&instanceVar->reply, 1U, s->number);
							putNodeId(&instanceVar->reply, 0U, s->token);
							putDuration(&instanceVar->reply, s->timeout);
							newNonce(&s->nonce);
							putNonce(&instanceVar->reply, &s->nonce);
							putCertificate(&instanceVar->reply);
							putEndpoints(&instanceVar->reply, false); /* it has just been given */
							putNullString(&instanceVar->reply); /* no software certificates */
							putProof(&instanceVar->reply, &instanceVar->security, &client);
							putU32(&instanceVar->reply, instanceVar->receiveSize);
							opcuaTraceActivity(instanceVar->inst_id, 142U);
							createSession_result = Good;
						}
					}
				}
			}
		}
	}
	return createSession_result;
}


uint32_t activateSession(OPCUA_INSTANCEDATA_T * const instanceVar)
{
	USER_TOKEN_T token = {TOKEN_OTHER, NULL, 0U, NULL, 0U};
	SIGNATURE_T signature = {NULL, 0U, NULL, 0U};
	SECRET_T secret = {{0U}, 0U};
	SESSION_INSTANCEDATA_T *s = NULL;
	bool valid = false;
	uint32_t problem = Good;

	uint32_t activateSession_result;

	opcuaTraceActivity(instanceVar->inst_id, 143U);
	getSignature(&instanceVar->request, &signature);
	skipCertificates(&instanceVar->request);
	skipStrings(&instanceVar->request); /* languages */
	getUserToken(&instanceVar->request, &token);
	skipString(&instanceVar->request); /* signature of the user token */
	skipString(&instanceVar->request);
	s = findSession(instanceVar->authToken);
	if (instanceVar->request.bad) {
		opcuaTraceActivity(instanceVar->inst_id, 144U);
		opcuaTraceActivity(instanceVar->inst_id, 166U);
		activateSession_result = BadDecodingError;
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 145U);
		if (s == NULL) {
			opcuaTraceActivity(instanceVar->inst_id, 146U);
			opcuaTraceActivity(instanceVar->inst_id, 166U);
			activateSession_result = BadSessionIdInvalid;
		} else {
			opcuaTraceActivity(instanceVar->inst_id, 147U);
			if (!isSamePrint(&s->client, &instanceVar->security.print)) {
				opcuaTraceActivity(instanceVar->inst_id, 148U);
				opcuaTraceActivity(instanceVar->inst_id, 166U);
				activateSession_result = refuseLogin(s, &token, SESSION_REFUSED, BadSecurityChecksFailed);
			} else {
				opcuaTraceActivity(instanceVar->inst_id, 149U);
				if (instanceVar->security.on && !isProof(&instanceVar->security, &signature, &s->nonce)) {
					opcuaTraceActivity(instanceVar->inst_id, 150U);
					opcuaTraceActivity(instanceVar->inst_id, 166U);
					activateSession_result = refuseLogin(s, &token, SESSION_REFUSED, BadApplicationSignatureInvalid);
				} else {
					opcuaTraceActivity(instanceVar->inst_id, 151U);
					if (token.kind == TOKEN_OTHER) {
						opcuaTraceActivity(instanceVar->inst_id, 152U);
						opcuaTraceActivity(instanceVar->inst_id, 166U);
						activateSession_result = refuseLogin(s, &token, LOGIN_MISSING, BadIdentityTokenRejected);
					} else {
						opcuaTraceActivity(instanceVar->inst_id, 153U);
						if (token.kind == TOKEN_UNREADABLE) {
							opcuaTraceActivity(instanceVar->inst_id, 154U);
							opcuaTraceActivity(instanceVar->inst_id, 166U);
							activateSession_result = refuseLogin(s, &token, LOGIN_CLEAR_TEXT, BadIdentityTokenInvalid);
						} else {
							opcuaTraceActivity(instanceVar->inst_id, 155U);
							if (token.kind == TOKEN_USER && isLoginLocked()) {
								opcuaTraceActivity(instanceVar->inst_id, 156U);
								opcuaTraceActivity(instanceVar->inst_id, 166U);
								activateSession_result = refuseLogin(s, &token, LOGIN_LOCKED, BadUserAccessDenied);
							} else {
								opcuaTraceActivity(instanceVar->inst_id, 157U);
								valid = token.kind == TOKEN_ANONYMOUS
								        || (decryptSecret(token.secret, token.secretLength, &secret) && takePassword(&secret, &s->nonce));
								if (!valid) {
									opcuaTraceActivity(instanceVar->inst_id, 158U);
									opcuaTraceActivity(instanceVar->inst_id, 166U);
									activateSession_result = refuseLogin(s, &token, LOGIN_UNREADABLE, BadIdentityTokenInvalid);
								} else {
									opcuaTraceActivity(instanceVar->inst_id, 159U);
									instanceVar->login = findUser(token.name, token.nameLength, secret.bytes, secret.length);
									forgetSecret(&secret);
									if (instanceVar->login == NOBODY && token.kind == TOKEN_ANONYMOUS) {
										opcuaTraceActivity(instanceVar->inst_id, 160U);
										opcuaTraceActivity(instanceVar->inst_id, 166U);
										activateSession_result = refuseLogin(s, &token, LOGIN_MISSING, BadIdentityTokenRejected);
									} else {
										opcuaTraceActivity(instanceVar->inst_id, 161U);
										if (instanceVar->login == NOBODY) {
											opcuaTraceActivity(instanceVar->inst_id, 162U);
											opcuaTraceActivity(instanceVar->inst_id, 166U);
											activateSession_result = refuseLogin(s, &token, LOGIN_WRONG, BadUserAccessDenied);
										} else {
											opcuaTraceActivity(instanceVar->inst_id, 163U);
											problem = askSession(instanceVar, evActivate);
											if (problem != Good) {
												opcuaTraceActivity(instanceVar->inst_id, 164U);
												opcuaTraceActivity(instanceVar->inst_id, 166U);
												activateSession_result = refuseLogin(s, &token, SESSION_REFUSED, problem);
											} else {
												opcuaTraceActivity(instanceVar->inst_id, 165U);
												logLogin(s, &token, LOGIN_ACCEPTED);
												beginReply(instanceVar, ACTIVATE_SESSION_RESPONSE, Good);
												newNonce(&s->nonce); /* the last one is used up */
												putNonce(&instanceVar->reply, &s->nonce);
												putNullString(&instanceVar->reply); /* no results */
												putNullString(&instanceVar->reply); /* no diagnostics */
												opcuaTraceActivity(instanceVar->inst_id, 166U);
												activateSession_result = Good;
											}
										}
									}
								}
							}
						}
					}
				}
			}
		}
	}
	return activateSession_result;
}


uint32_t closeSession(OPCUA_INSTANCEDATA_T * const instanceVar)
{
	uint32_t problem = Good;

	uint32_t closeSession_result;

	opcuaTraceActivity(instanceVar->inst_id, 167U);
	skipBytes(&instanceVar->request, 1U); /* delete the subscriptions? they end with the session anyway */
	if (instanceVar->request.bad) {
		opcuaTraceActivity(instanceVar->inst_id, 168U);
		opcuaTraceActivity(instanceVar->inst_id, 172U);
		closeSession_result = BadDecodingError;
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 169U);
		problem = askSession(instanceVar, evCloseSession);
		if (problem != Good) {
			opcuaTraceActivity(instanceVar->inst_id, 170U);
			opcuaTraceActivity(instanceVar->inst_id, 172U);
			closeSession_result = problem;
		} else {
			opcuaTraceActivity(instanceVar->inst_id, 171U);
			beginReply(instanceVar, CLOSE_SESSION_RESPONSE, Good);
			opcuaTraceActivity(instanceVar->inst_id, 172U);
			closeSession_result = Good;
		}
	}
	return closeSession_result;
}


uint32_t otherService(OPCUA_INSTANCEDATA_T * const instanceVar)
{
	uint32_t problem = Good;

	uint32_t otherService_result;

	opcuaTraceActivity(instanceVar->inst_id, 173U);
	if (instanceVar->authToken == 0U) {
		opcuaTraceActivity(instanceVar->inst_id, 174U);
		opcuaTraceActivity(instanceVar->inst_id, 178U);
		otherService_result = BadServiceUnsupported;
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 175U);
		problem = askSession(instanceVar, evRequest);
		if (problem != Good) {
			opcuaTraceActivity(instanceVar->inst_id, 176U);
			opcuaTraceActivity(instanceVar->inst_id, 178U);
			otherService_result = problem;
		} else {
			opcuaTraceActivity(instanceVar->inst_id, 177U);
			opcuaTraceActivity(instanceVar->inst_id, 178U);
			otherService_result = BadServiceUnsupported;
		}
	}
	return otherService_result;
}


uint32_t askSession(OPCUA_INSTANCEDATA_T * const instanceVar, SESSION_EVENT_T event)
{
	SESSION_INSTANCEDATA_T *s = NULL;

	uint32_t askSession_result;

	opcuaTraceActivity(instanceVar->inst_id, 179U);
	s = findSession(instanceVar->authToken);
	if (s == NULL) {
		opcuaTraceActivity(instanceVar->inst_id, 180U);
		opcuaTraceActivity(instanceVar->inst_id, 182U);
		askSession_result = BadSessionIdInvalid;
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 181U);
		s->asking = instanceVar->channelId;
		s->login = instanceVar->login;
		s->result = BadSecureChannelIdInvalid; /* unless a transition accepts the event */
		dispatchSession(s, event);
		opcuaTraceActivity(instanceVar->inst_id, 182U);
		askSession_result = s->result;
	}
	return askSession_result;
}


uint32_t browse(OPCUA_INSTANCEDATA_T * const instanceVar)
{
	bool all = false;
	uint32_t left = 0U;
	uint32_t problem = Good;

	uint32_t browse_result;

	opcuaTraceActivity(instanceVar->inst_id, 183U);
	all = getView(&instanceVar->request);
	instanceVar->query.max = getU32(&instanceVar->request);
	left = getU32(&instanceVar->request);
	if (instanceVar->request.bad) {
		opcuaTraceActivity(instanceVar->inst_id, 184U);
		opcuaTraceActivity(instanceVar->inst_id, 200U);
		browse_result = BadDecodingError;
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 185U);
		problem = askSession(instanceVar, evRequest);
		if (problem != Good) {
			opcuaTraceActivity(instanceVar->inst_id, 186U);
			opcuaTraceActivity(instanceVar->inst_id, 200U);
			browse_result = problem;
		} else {
			opcuaTraceActivity(instanceVar->inst_id, 187U);
			if (!all) {
				opcuaTraceActivity(instanceVar->inst_id, 188U);
				opcuaTraceActivity(instanceVar->inst_id, 200U);
				browse_result = BadViewIdUnknown;
			} else {
				opcuaTraceActivity(instanceVar->inst_id, 189U);
				if (left == 0U || left == NULL_LENGTH) {
					opcuaTraceActivity(instanceVar->inst_id, 190U);
					opcuaTraceActivity(instanceVar->inst_id, 200U);
					browse_result = BadNothingToDo;
				} else {
					opcuaTraceActivity(instanceVar->inst_id, 191U);
					if (left > BROWSE_MAX) {
						opcuaTraceActivity(instanceVar->inst_id, 192U);
						opcuaTraceActivity(instanceVar->inst_id, 200U);
						browse_result = BadTooManyOperations;
					} else {
						opcuaTraceActivity(instanceVar->inst_id, 193U);
						instanceVar->pointUsed = false;
						beginReply(instanceVar, BROWSE_RESPONSE, Good);
						putU32(&instanceVar->reply, left);
						while (!(left == 0U)) {
							opcuaTraceActivity(instanceVar->inst_id, 195U);
							left--;
							problem = checkQuery(instanceVar);
							if (problem == Good) {
								opcuaTraceActivity(instanceVar->inst_id, 198U);
								putReferences(instanceVar, left);
							} else {
								opcuaTraceActivity(instanceVar->inst_id, 199U);
								putBadResult(&instanceVar->reply, problem);
							}
						}
						opcuaTraceActivity(instanceVar->inst_id, 194U);
						putNullString(&instanceVar->reply);
						if (instanceVar->request.bad) {
							opcuaTraceActivity(instanceVar->inst_id, 196U);
							opcuaTraceActivity(instanceVar->inst_id, 200U);
							browse_result = BadDecodingError;
						} else {
							opcuaTraceActivity(instanceVar->inst_id, 197U);
							opcuaTraceActivity(instanceVar->inst_id, 200U);
							browse_result = Good;
						}
					}
				}
			}
		}
	}
	return browse_result;
}


uint32_t checkQuery(OPCUA_INSTANCEDATA_T * const instanceVar)
{
	bool typeKnown = false;

	uint32_t checkQuery_result;

	opcuaTraceActivity(instanceVar->inst_id, 201U);
	instanceVar->query.node = findNode(getNodeId(&instanceVar->request));
	instanceVar->query.direction = getU32(&instanceVar->request);
	typeKnown = getReferenceType(&instanceVar->request, &instanceVar->query);
	instanceVar->query.subtypes = getU8(&instanceVar->request) != 0U;
	instanceVar->query.classMask = getU32(&instanceVar->request);
	instanceVar->query.resultMask = getU32(&instanceVar->request);
	instanceVar->query.position = 0U;
	if (instanceVar->request.bad) {
		opcuaTraceActivity(instanceVar->inst_id, 202U);
		opcuaTraceActivity(instanceVar->inst_id, 210U);
		checkQuery_result = BadDecodingError;
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 203U);
		if (instanceVar->query.node == NULL) {
			opcuaTraceActivity(instanceVar->inst_id, 204U);
			opcuaTraceActivity(instanceVar->inst_id, 210U);
			checkQuery_result = BadNodeIdUnknown;
		} else {
			opcuaTraceActivity(instanceVar->inst_id, 205U);
			if (instanceVar->query.direction > 2U) {
				opcuaTraceActivity(instanceVar->inst_id, 206U);
				opcuaTraceActivity(instanceVar->inst_id, 210U);
				checkQuery_result = BadBrowseDirectionInvalid;
			} else {
				opcuaTraceActivity(instanceVar->inst_id, 207U);
				if (!typeKnown) {
					opcuaTraceActivity(instanceVar->inst_id, 208U);
					opcuaTraceActivity(instanceVar->inst_id, 210U);
					checkQuery_result = BadReferenceTypeIdInvalid;
				} else {
					opcuaTraceActivity(instanceVar->inst_id, 209U);
					opcuaTraceActivity(instanceVar->inst_id, 210U);
					checkQuery_result = Good;
				}
			}
		}
	}
	return checkQuery_result;
}


void putReferences(OPCUA_INSTANCEDATA_T * const instanceVar, uint32_t left)
{
	uint32_t limit = instanceVar->sendSize - RESULT_SIZE * left - 8U; /* room for the other results and the end */
	uint32_t start = 0U;
	uint32_t found = 0U;
	bool more = false;
	bool written = false;
	REFERENCE_T reference;
	SESSION_INSTANCEDATA_T *s = findSession(instanceVar->authToken);

	opcuaTraceActivity(instanceVar->inst_id, 211U);
	start = beginResult(&instanceVar->reply);
	for (;;) {
		more = nextReference(&instanceVar->query, &reference);
		if (!more) {
			opcuaTraceActivity(instanceVar->inst_id, 212U);
			endResult(&instanceVar->reply, start, found, 0U);
			break;
		}
		opcuaTraceActivity(instanceVar->inst_id, 213U);
		if (instanceVar->query.max != 0U && found == instanceVar->query.max) {
			opcuaTraceActivity(instanceVar->inst_id, 214U);
		} else {
			opcuaTraceActivity(instanceVar->inst_id, 215U);
			written = putReference(&instanceVar->reply, instanceVar->query.resultMask, &reference, limit);
			if (written) {
				opcuaTraceActivity(instanceVar->inst_id, 216U);
				found++;
				continue;
			}
			opcuaTraceActivity(instanceVar->inst_id, 217U);
		}
		if (instanceVar->pointUsed) {
			opcuaTraceActivity(instanceVar->inst_id, 218U);
			instanceVar->reply.count = start;
			putBadResult(&instanceVar->reply, BadNoContinuationPoints);
			break;
		}
		opcuaTraceActivity(instanceVar->inst_id, 219U);
		instanceVar->pointUsed = true;
		s->paused = instanceVar->query;
		s->paused.position = reference.position;
		s->paused.number = newPoint();
		endResult(&instanceVar->reply, start, found, s->paused.number);
		break;
	}
	opcuaTraceActivity(instanceVar->inst_id, 220U);
}


uint32_t browseNext(OPCUA_INSTANCEDATA_T * const instanceVar)
{
	bool release = false;
	bool valid = false;
	uint32_t left = 0U;
	uint32_t problem = Good;

	uint32_t browseNext_result;

	opcuaTraceActivity(instanceVar->inst_id, 221U);
	release = getU8(&instanceVar->request) != 0U;
	left = getU32(&instanceVar->request);
	if (instanceVar->request.bad) {
		opcuaTraceActivity(instanceVar->inst_id, 222U);
		opcuaTraceActivity(instanceVar->inst_id, 238U);
		browseNext_result = BadDecodingError;
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 223U);
		problem = askSession(instanceVar, evRequest);
		if (problem != Good) {
			opcuaTraceActivity(instanceVar->inst_id, 224U);
			opcuaTraceActivity(instanceVar->inst_id, 238U);
			browseNext_result = problem;
		} else {
			opcuaTraceActivity(instanceVar->inst_id, 225U);
			if (left == 0U || left == NULL_LENGTH) {
				opcuaTraceActivity(instanceVar->inst_id, 226U);
				opcuaTraceActivity(instanceVar->inst_id, 238U);
				browseNext_result = BadNothingToDo;
			} else {
				opcuaTraceActivity(instanceVar->inst_id, 227U);
				if (left > BROWSE_MAX) {
					opcuaTraceActivity(instanceVar->inst_id, 228U);
					opcuaTraceActivity(instanceVar->inst_id, 238U);
					browseNext_result = BadTooManyOperations;
				} else {
					opcuaTraceActivity(instanceVar->inst_id, 229U);
					if (release) {
						opcuaTraceActivity(instanceVar->inst_id, 230U);
						opcuaTraceActivity(instanceVar->inst_id, 238U);
						browseNext_result = releasePoints(instanceVar, left);
					} else {
						opcuaTraceActivity(instanceVar->inst_id, 231U);
						instanceVar->pointUsed = false;
						beginReply(instanceVar, BROWSE_NEXT_RESPONSE, Good);
						putU32(&instanceVar->reply, left);
						while (!(left == 0U)) {
							opcuaTraceActivity(instanceVar->inst_id, 233U);
							left--;
							valid = takePoint(instanceVar);
							if (valid) {
								opcuaTraceActivity(instanceVar->inst_id, 236U);
								putReferences(instanceVar, left);
							} else {
								opcuaTraceActivity(instanceVar->inst_id, 237U);
								putBadResult(&instanceVar->reply, BadContinuationPointInvalid);
							}
						}
						opcuaTraceActivity(instanceVar->inst_id, 232U);
						putNullString(&instanceVar->reply);
						if (instanceVar->request.bad) {
							opcuaTraceActivity(instanceVar->inst_id, 234U);
							opcuaTraceActivity(instanceVar->inst_id, 238U);
							browseNext_result = BadDecodingError;
						} else {
							opcuaTraceActivity(instanceVar->inst_id, 235U);
							opcuaTraceActivity(instanceVar->inst_id, 238U);
							browseNext_result = Good;
						}
					}
				}
			}
		}
	}
	return browseNext_result;
}


bool takePoint(OPCUA_INSTANCEDATA_T * const instanceVar)
{
	SESSION_INSTANCEDATA_T *s = findSession(instanceVar->authToken);
	uint32_t point = 0U;

	bool takePoint_result;

	opcuaTraceActivity(instanceVar->inst_id, 239U);
	point = getPoint(&instanceVar->request);
	if (point == 0U || point != s->paused.number) {
		opcuaTraceActivity(instanceVar->inst_id, 240U);
		opcuaTraceActivity(instanceVar->inst_id, 242U);
		takePoint_result = false;
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 241U);
		instanceVar->query = s->paused;
		s->paused.number = 0U;
		opcuaTraceActivity(instanceVar->inst_id, 242U);
		takePoint_result = true;
	}
	return takePoint_result;
}


uint32_t releasePoints(OPCUA_INSTANCEDATA_T * const instanceVar, uint32_t left)
{
	uint32_t releasePoints_result;

	opcuaTraceActivity(instanceVar->inst_id, 243U);
	while (left > 0U) {
		opcuaTraceActivity(instanceVar->inst_id, 244U);
		(void)takePoint(instanceVar);
		left--;
	}
	opcuaTraceActivity(instanceVar->inst_id, 245U);
	if (instanceVar->request.bad) {
		opcuaTraceActivity(instanceVar->inst_id, 246U);
		opcuaTraceActivity(instanceVar->inst_id, 248U);
		releasePoints_result = BadDecodingError;
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 247U);
		beginReply(instanceVar, BROWSE_NEXT_RESPONSE, Good);
		putNullString(&instanceVar->reply); /* no results */
		putNullString(&instanceVar->reply); /* no diagnostics */
		opcuaTraceActivity(instanceVar->inst_id, 248U);
		releasePoints_result = Good;
	}
	return releasePoints_result;
}


uint32_t readValues(OPCUA_INSTANCEDATA_T * const instanceVar)
{
	double maxAge = 0.0;
	uint32_t left = 0U;
	uint32_t problem = Good;

	uint32_t readValues_result;

	opcuaTraceActivity(instanceVar->inst_id, 249U);
	maxAge = getDouble(&instanceVar->request);
	instanceVar->stamps = getU32(&instanceVar->request);
	left = getU32(&instanceVar->request);
	if (instanceVar->request.bad) {
		opcuaTraceActivity(instanceVar->inst_id, 250U);
		opcuaTraceActivity(instanceVar->inst_id, 268U);
		readValues_result = BadDecodingError;
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 251U);
		problem = askSession(instanceVar, evRequest);
		if (problem != Good) {
			opcuaTraceActivity(instanceVar->inst_id, 252U);
			opcuaTraceActivity(instanceVar->inst_id, 268U);
			readValues_result = problem;
		} else {
			opcuaTraceActivity(instanceVar->inst_id, 253U);
			if (maxAge < 0.0) {
				opcuaTraceActivity(instanceVar->inst_id, 254U);
				opcuaTraceActivity(instanceVar->inst_id, 268U);
				readValues_result = BadMaxAgeInvalid;
			} else {
				opcuaTraceActivity(instanceVar->inst_id, 255U);
				if (instanceVar->stamps > 3U) {
					opcuaTraceActivity(instanceVar->inst_id, 256U);
					opcuaTraceActivity(instanceVar->inst_id, 268U);
					readValues_result = BadTimestampsToReturnInvalid;
				} else {
					opcuaTraceActivity(instanceVar->inst_id, 257U);
					if (left == 0U || left == NULL_LENGTH) {
						opcuaTraceActivity(instanceVar->inst_id, 258U);
						opcuaTraceActivity(instanceVar->inst_id, 268U);
						readValues_result = BadNothingToDo;
					} else {
						opcuaTraceActivity(instanceVar->inst_id, 259U);
						if (left > READ_MAX) {
							opcuaTraceActivity(instanceVar->inst_id, 260U);
							opcuaTraceActivity(instanceVar->inst_id, 268U);
							readValues_result = BadTooManyOperations;
						} else {
							opcuaTraceActivity(instanceVar->inst_id, 261U);
							updateServer();
							updateDevice(); /* once, so the values belong together */
							beginReply(instanceVar, READ_RESPONSE, Good);
							putU32(&instanceVar->reply, left);
							while (!(left == 0U)) {
								opcuaTraceActivity(instanceVar->inst_id, 263U);
								left--;
								problem = readNode(instanceVar);
								if (problem == Good) {
									opcuaTraceActivity(instanceVar->inst_id, 266U);
								} else {
									opcuaTraceActivity(instanceVar->inst_id, 267U);
									putBadValue(&instanceVar->reply, problem, instanceVar->stamps);
								}
							}
							opcuaTraceActivity(instanceVar->inst_id, 262U);
							putNullString(&instanceVar->reply);
							if (instanceVar->request.bad) {
								opcuaTraceActivity(instanceVar->inst_id, 264U);
								opcuaTraceActivity(instanceVar->inst_id, 268U);
								readValues_result = BadDecodingError;
							} else {
								opcuaTraceActivity(instanceVar->inst_id, 265U);
								opcuaTraceActivity(instanceVar->inst_id, 268U);
								readValues_result = Good;
							}
						}
					}
				}
			}
		}
	}
	return readValues_result;
}


uint32_t readNode(OPCUA_INSTANCEDATA_T * const instanceVar)
{
	const NODE_T *node = NULL;
	uint32_t attribute = 0U;
	bool part = false;

	uint32_t readNode_result;

	opcuaTraceActivity(instanceVar->inst_id, 269U);
	node = findNode(getNodeId(&instanceVar->request));
	attribute = getU32(&instanceVar->request);
	part = getRange(&instanceVar->request);
	skipQualifiedName(&instanceVar->request); /* the encoding: no longer used */
	if (node == NULL) {
		opcuaTraceActivity(instanceVar->inst_id, 270U);
		opcuaTraceActivity(instanceVar->inst_id, 276U);
		readNode_result = BadNodeIdUnknown;
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 271U);
		if (!hasAttribute(node, attribute)) {
			opcuaTraceActivity(instanceVar->inst_id, 272U);
			opcuaTraceActivity(instanceVar->inst_id, 276U);
			readNode_result = BadAttributeIdInvalid;
		} else {
			opcuaTraceActivity(instanceVar->inst_id, 273U);
			if (part) {
				opcuaTraceActivity(instanceVar->inst_id, 274U);
				opcuaTraceActivity(instanceVar->inst_id, 276U);
				readNode_result = BadIndexRangeInvalid;
			} else {
				opcuaTraceActivity(instanceVar->inst_id, 275U);
				putDataValue(&instanceVar->reply, node, attribute, instanceVar->stamps, mayWrite(userOf(instanceVar->authToken)));
				opcuaTraceActivity(instanceVar->inst_id, 276U);
				readNode_result = Good;
			}
		}
	}
	return readNode_result;
}


uint32_t writeValues(OPCUA_INSTANCEDATA_T * const instanceVar)
{
	uint32_t left = 0U;
	uint32_t start = 0U;
	uint32_t problem = Good;

	uint32_t writeValues_result;

	opcuaTraceActivity(instanceVar->inst_id, 277U);
	left = getU32(&instanceVar->request);
	if (instanceVar->request.bad) {
		opcuaTraceActivity(instanceVar->inst_id, 278U);
		opcuaTraceActivity(instanceVar->inst_id, 290U);
		writeValues_result = BadDecodingError;
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 279U);
		problem = askSession(instanceVar, evRequest);
		if (problem != Good) {
			opcuaTraceActivity(instanceVar->inst_id, 280U);
			opcuaTraceActivity(instanceVar->inst_id, 290U);
			writeValues_result = problem;
		} else {
			opcuaTraceActivity(instanceVar->inst_id, 281U);
			if (left == 0U || left == NULL_LENGTH) {
				opcuaTraceActivity(instanceVar->inst_id, 282U);
				opcuaTraceActivity(instanceVar->inst_id, 290U);
				writeValues_result = BadNothingToDo;
			} else {
				opcuaTraceActivity(instanceVar->inst_id, 283U);
				if (left > WRITE_MAX) {
					opcuaTraceActivity(instanceVar->inst_id, 284U);
					opcuaTraceActivity(instanceVar->inst_id, 290U);
					writeValues_result = BadTooManyOperations;
				} else {
					opcuaTraceActivity(instanceVar->inst_id, 285U);
					start = instanceVar->request.at;
					skipWriteValues(&instanceVar->request, left);
					if (instanceVar->request.bad) {
						opcuaTraceActivity(instanceVar->inst_id, 286U);
						opcuaTraceActivity(instanceVar->inst_id, 290U);
						writeValues_result = BadDecodingError;
					} else {
						opcuaTraceActivity(instanceVar->inst_id, 287U);
						instanceVar->request.at = start;
						updateServer();
						beginReply(instanceVar, WRITE_RESPONSE, Good);
						putU32(&instanceVar->reply, left);
						while (!(left == 0U)) {
							opcuaTraceActivity(instanceVar->inst_id, 289U);
							problem = writeNode(instanceVar);
							putU32(&instanceVar->reply, problem);
							left--;
						}
						opcuaTraceActivity(instanceVar->inst_id, 288U);
						putNullString(&instanceVar->reply);
						opcuaTraceActivity(instanceVar->inst_id, 290U);
						writeValues_result = Good;
					}
				}
			}
		}
	}
	return writeValues_result;
}


uint32_t writeNode(OPCUA_INSTANCEDATA_T * const instanceVar)
{
	const NODE_T *node = NULL;
	uint32_t attribute = 0U;
	bool part = false;
	NEW_VALUE_T value;

	uint32_t writeNode_result;

	opcuaTraceActivity(instanceVar->inst_id, 291U);
	node = findNode(getNodeId(&instanceVar->request));
	attribute = getU32(&instanceVar->request);
	part = getRange(&instanceVar->request);
	getNewValue(&instanceVar->request, &value);
	if (node == NULL) {
		opcuaTraceActivity(instanceVar->inst_id, 292U);
		opcuaTraceActivity(instanceVar->inst_id, 308U);
		writeNode_result = BadNodeIdUnknown;
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 293U);
		if (!hasAttribute(node, attribute)) {
			opcuaTraceActivity(instanceVar->inst_id, 294U);
			opcuaTraceActivity(instanceVar->inst_id, 308U);
			writeNode_result = BadAttributeIdInvalid;
		} else {
			opcuaTraceActivity(instanceVar->inst_id, 295U);
			if (!isWritable(node, attribute)) {
				opcuaTraceActivity(instanceVar->inst_id, 296U);
				opcuaTraceActivity(instanceVar->inst_id, 308U);
				writeNode_result = BadNotWritable;
			} else {
				opcuaTraceActivity(instanceVar->inst_id, 297U);
				if (!mayWrite(userOf(instanceVar->authToken))) {
					opcuaTraceActivity(instanceVar->inst_id, 298U);
					opcuaTraceActivity(instanceVar->inst_id, 308U);
					writeNode_result = refuseWrite(findSession(instanceVar->authToken), node->id);
				} else {
					opcuaTraceActivity(instanceVar->inst_id, 299U);
					if (part) {
						opcuaTraceActivity(instanceVar->inst_id, 300U);
						opcuaTraceActivity(instanceVar->inst_id, 308U);
						writeNode_result = BadWriteNotSupported;
					} else {
						opcuaTraceActivity(instanceVar->inst_id, 301U);
						if (value.extra || value.status != Good) {
							opcuaTraceActivity(instanceVar->inst_id, 302U);
							opcuaTraceActivity(instanceVar->inst_id, 308U);
							writeNode_result = BadWriteNotSupported;
						} else {
							opcuaTraceActivity(instanceVar->inst_id, 303U);
							if (!isRightType(node, &value)) {
								opcuaTraceActivity(instanceVar->inst_id, 304U);
								opcuaTraceActivity(instanceVar->inst_id, 308U);
								writeNode_result = BadTypeMismatch;
							} else {
								opcuaTraceActivity(instanceVar->inst_id, 305U);
								if (!isInRange(&instanceVar->request, node, &value)) {
									opcuaTraceActivity(instanceVar->inst_id, 306U);
									opcuaTraceActivity(instanceVar->inst_id, 308U);
									writeNode_result = BadOutOfRange;
								} else {
									opcuaTraceActivity(instanceVar->inst_id, 307U);
									opcuaTraceActivity(instanceVar->inst_id, 308U);
									writeNode_result = storeValue(&instanceVar->request, node, &value);
								}
							}
						}
					}
				}
			}
		}
	}
	return writeNode_result;
}


uint32_t findServers(OPCUA_INSTANCEDATA_T * const instanceVar)
{
	bool wantedHere = false;

	uint32_t findServers_result;

	opcuaTraceActivity(instanceVar->inst_id, 309U);
	takeClientUrl(&instanceVar->request);
	skipStrings(&instanceVar->request); /* languages */
	wantedHere = getServerUris(&instanceVar->request);
	if (instanceVar->request.bad) {
		opcuaTraceActivity(instanceVar->inst_id, 310U);
		opcuaTraceActivity(instanceVar->inst_id, 314U);
		findServers_result = BadDecodingError;
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 311U);
		beginReply(instanceVar, FIND_SERVERS_RESPONSE, Good);
		if (wantedHere) {
			opcuaTraceActivity(instanceVar->inst_id, 312U);
			putU32(&instanceVar->reply, 1U);
			putServer(&instanceVar->reply);
		} else {
			opcuaTraceActivity(instanceVar->inst_id, 313U);
			putU32(&instanceVar->reply, 0U);
		}
		opcuaTraceActivity(instanceVar->inst_id, 314U);
		findServers_result = Good;
	}
	return findServers_result;
}


uint32_t registerNodes(OPCUA_INSTANCEDATA_T * const instanceVar)
{
	uint32_t left = 0U;
	uint32_t problem = Good;

	uint32_t registerNodes_result;

	opcuaTraceActivity(instanceVar->inst_id, 315U);
	left = getU32(&instanceVar->request);
	if (instanceVar->request.bad) {
		opcuaTraceActivity(instanceVar->inst_id, 316U);
		opcuaTraceActivity(instanceVar->inst_id, 326U);
		registerNodes_result = BadDecodingError;
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 317U);
		problem = askSession(instanceVar, evRequest);
		if (problem != Good) {
			opcuaTraceActivity(instanceVar->inst_id, 318U);
			opcuaTraceActivity(instanceVar->inst_id, 326U);
			registerNodes_result = problem;
		} else {
			opcuaTraceActivity(instanceVar->inst_id, 319U);
			if (left == 0U || left == NULL_LENGTH) {
				opcuaTraceActivity(instanceVar->inst_id, 320U);
				opcuaTraceActivity(instanceVar->inst_id, 326U);
				registerNodes_result = BadNothingToDo;
			} else {
				opcuaTraceActivity(instanceVar->inst_id, 321U);
				if (left > REGISTER_MAX) {
					opcuaTraceActivity(instanceVar->inst_id, 322U);
					opcuaTraceActivity(instanceVar->inst_id, 326U);
					registerNodes_result = BadTooManyOperations;
				} else {
					opcuaTraceActivity(instanceVar->inst_id, 323U);
					beginReply(instanceVar, REGISTER_NODES_RESPONSE, Good);
					putU32(&instanceVar->reply, left);
					copyNodeIds(&instanceVar->request, &instanceVar->reply, left); /* there is no faster way to them */
					putNullString(&instanceVar->reply); /* no diagnostics */
					if (instanceVar->request.bad) {
						opcuaTraceActivity(instanceVar->inst_id, 324U);
						opcuaTraceActivity(instanceVar->inst_id, 326U);
						registerNodes_result = BadDecodingError;
					} else {
						opcuaTraceActivity(instanceVar->inst_id, 325U);
						opcuaTraceActivity(instanceVar->inst_id, 326U);
						registerNodes_result = Good;
					}
				}
			}
		}
	}
	return registerNodes_result;
}


uint32_t unregisterNodes(OPCUA_INSTANCEDATA_T * const instanceVar)
{
	uint32_t left = 0U;
	uint32_t problem = Good;

	uint32_t unregisterNodes_result;

	opcuaTraceActivity(instanceVar->inst_id, 327U);
	left = getU32(&instanceVar->request);
	if (instanceVar->request.bad) {
		opcuaTraceActivity(instanceVar->inst_id, 328U);
		opcuaTraceActivity(instanceVar->inst_id, 338U);
		unregisterNodes_result = BadDecodingError;
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 329U);
		problem = askSession(instanceVar, evRequest);
		if (problem != Good) {
			opcuaTraceActivity(instanceVar->inst_id, 330U);
			opcuaTraceActivity(instanceVar->inst_id, 338U);
			unregisterNodes_result = problem;
		} else {
			opcuaTraceActivity(instanceVar->inst_id, 331U);
			if (left == 0U || left == NULL_LENGTH) {
				opcuaTraceActivity(instanceVar->inst_id, 332U);
				opcuaTraceActivity(instanceVar->inst_id, 338U);
				unregisterNodes_result = BadNothingToDo;
			} else {
				opcuaTraceActivity(instanceVar->inst_id, 333U);
				if (left > REGISTER_MAX) {
					opcuaTraceActivity(instanceVar->inst_id, 334U);
					opcuaTraceActivity(instanceVar->inst_id, 338U);
					unregisterNodes_result = BadTooManyOperations;
				} else {
					opcuaTraceActivity(instanceVar->inst_id, 335U);
					beginReply(instanceVar, UNREGISTER_NODES_RESPONSE, Good);
					skipNodeIds(&instanceVar->request, left);
					if (instanceVar->request.bad) {
						opcuaTraceActivity(instanceVar->inst_id, 336U);
						opcuaTraceActivity(instanceVar->inst_id, 338U);
						unregisterNodes_result = BadDecodingError;
					} else {
						opcuaTraceActivity(instanceVar->inst_id, 337U);
						opcuaTraceActivity(instanceVar->inst_id, 338U);
						unregisterNodes_result = Good;
					}
				}
			}
		}
	}
	return unregisterNodes_result;
}


uint32_t translatePaths(OPCUA_INSTANCEDATA_T * const instanceVar)
{
	uint32_t left = 0U;
	uint32_t problem = Good;

	uint32_t translatePaths_result;

	opcuaTraceActivity(instanceVar->inst_id, 339U);
	left = getU32(&instanceVar->request);
	if (instanceVar->request.bad) {
		opcuaTraceActivity(instanceVar->inst_id, 340U);
		opcuaTraceActivity(instanceVar->inst_id, 354U);
		translatePaths_result = BadDecodingError;
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 341U);
		problem = askSession(instanceVar, evRequest);
		if (problem != Good) {
			opcuaTraceActivity(instanceVar->inst_id, 342U);
			opcuaTraceActivity(instanceVar->inst_id, 354U);
			translatePaths_result = problem;
		} else {
			opcuaTraceActivity(instanceVar->inst_id, 343U);
			if (left == 0U || left == NULL_LENGTH) {
				opcuaTraceActivity(instanceVar->inst_id, 344U);
				opcuaTraceActivity(instanceVar->inst_id, 354U);
				translatePaths_result = BadNothingToDo;
			} else {
				opcuaTraceActivity(instanceVar->inst_id, 345U);
				if (left > TRANSLATE_MAX) {
					opcuaTraceActivity(instanceVar->inst_id, 346U);
					opcuaTraceActivity(instanceVar->inst_id, 354U);
					translatePaths_result = BadTooManyOperations;
				} else {
					opcuaTraceActivity(instanceVar->inst_id, 347U);
					beginReply(instanceVar, TRANSLATE_RESPONSE, Good);
					putU32(&instanceVar->reply, left);
					while (!(left == 0U)) {
						opcuaTraceActivity(instanceVar->inst_id, 349U);
						left--;
						problem = translatePath(instanceVar);
						if (problem == Good) {
							opcuaTraceActivity(instanceVar->inst_id, 352U);
						} else {
							opcuaTraceActivity(instanceVar->inst_id, 353U);
							putNoMatch(&instanceVar->reply, problem);
						}
					}
					opcuaTraceActivity(instanceVar->inst_id, 348U);
					putNullString(&instanceVar->reply);
					if (instanceVar->request.bad) {
						opcuaTraceActivity(instanceVar->inst_id, 350U);
						opcuaTraceActivity(instanceVar->inst_id, 354U);
						translatePaths_result = BadDecodingError;
					} else {
						opcuaTraceActivity(instanceVar->inst_id, 351U);
						opcuaTraceActivity(instanceVar->inst_id, 354U);
						translatePaths_result = Good;
					}
				}
			}
		}
	}
	return translatePaths_result;
}


uint32_t translatePath(OPCUA_INSTANCEDATA_T * const instanceVar)
{
	MATCHES_T matches = {{NULL}, 1U};
	STEP_T step;
	uint32_t steps = 0U;
	uint32_t problem = Good;

	opcuaTraceActivity(instanceVar->inst_id, 355U);
	matches.nodes[0] = findNode(getNodeId(&instanceVar->request));
	steps = getCount(&instanceVar->request);
	if (matches.nodes[0] == NULL) {
		opcuaTraceActivity(instanceVar->inst_id, 356U);
		problem = BadNodeIdUnknown;
	} else if (steps == 0U) {
		opcuaTraceActivity(instanceVar->inst_id, 357U);
		problem = BadNothingToDo;
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 358U);
	}
	while (steps > 0U && !instanceVar->request.bad) {
		opcuaTraceActivity(instanceVar->inst_id, 359U);
		steps--;
		getStep(&instanceVar->request, &step);
		if (problem == Good) {
			opcuaTraceActivity(instanceVar->inst_id, 361U);
			problem = takeStep(instanceVar, &step, &matches);
		} else {
			opcuaTraceActivity(instanceVar->inst_id, 362U);
		}
	}
	opcuaTraceActivity(instanceVar->inst_id, 360U);
	if (problem == Good) {
		opcuaTraceActivity(instanceVar->inst_id, 363U);
		putMatches(&instanceVar->reply, &matches);
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 364U);
	}
	opcuaTraceActivity(instanceVar->inst_id, 365U);
	return problem;
}


uint32_t takeStep(OPCUA_INSTANCEDATA_T * const instanceVar, STEP_T * step, MATCHES_T * matches)
{
	bool few = false;

	uint32_t takeStep_result;

	opcuaTraceActivity(instanceVar->inst_id, 366U);
	if (step->length == 0U) {
		opcuaTraceActivity(instanceVar->inst_id, 367U);
		opcuaTraceActivity(instanceVar->inst_id, 373U);
		takeStep_result = BadBrowseNameInvalid;
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 368U);
		few = followStep(step, matches);
		if (!few) {
			opcuaTraceActivity(instanceVar->inst_id, 369U);
			opcuaTraceActivity(instanceVar->inst_id, 373U);
			takeStep_result = BadTooManyMatches;
		} else {
			opcuaTraceActivity(instanceVar->inst_id, 370U);
			if (matches->count == 0U) {
				opcuaTraceActivity(instanceVar->inst_id, 371U);
				opcuaTraceActivity(instanceVar->inst_id, 373U);
				takeStep_result = BadNoMatch;
			} else {
				opcuaTraceActivity(instanceVar->inst_id, 372U);
				opcuaTraceActivity(instanceVar->inst_id, 373U);
				takeStep_result = Good;
			}
		}
	}
	return takeStep_result;
}


uint32_t createSubscription(OPCUA_INSTANCEDATA_T * const instanceVar)
{
	SUBSCRIPTION_INSTANCEDATA_T *u = NULL;
	uint32_t problem = Good;
	bool enabled = false;
	double interval = 0.0;
	uint32_t lives = 0U;
	uint32_t alive = 0U;
	uint32_t most = 0U;
	uint8_t priority = 0U;

	uint32_t createSubscription_result;

	opcuaTraceActivity(instanceVar->inst_id, 374U);
	interval = getDouble(&instanceVar->request);
	lives = getU32(&instanceVar->request);
	alive = getU32(&instanceVar->request);
	most = getU32(&instanceVar->request);
	enabled = getU8(&instanceVar->request) != 0U;
	priority = getU8(&instanceVar->request);
	if (instanceVar->request.bad) {
		opcuaTraceActivity(instanceVar->inst_id, 375U);
		opcuaTraceActivity(instanceVar->inst_id, 381U);
		createSubscription_result = BadDecodingError;
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 376U);
		problem = askSession(instanceVar, evRequest);
		if (problem != Good) {
			opcuaTraceActivity(instanceVar->inst_id, 377U);
			opcuaTraceActivity(instanceVar->inst_id, 381U);
			createSubscription_result = problem;
		} else {
			opcuaTraceActivity(instanceVar->inst_id, 378U);
			u = placeForSubscription(instanceVar->authToken);
			if (u == NULL) {
				opcuaTraceActivity(instanceVar->inst_id, 379U);
				opcuaTraceActivity(instanceVar->inst_id, 381U);
				createSubscription_result = BadTooManySubscriptions;
			} else {
				opcuaTraceActivity(instanceVar->inst_id, 380U);
				u->enabled = enabled;
				u->most = most;
				u->priority = priority;
				setTimes(u, interval, lives, alive);
				dispatchSubscription(u, evStart);
				beginReply(instanceVar, CREATE_SUBSCRIPTION_RESPONSE, Good);
				putU32(&instanceVar->reply, u->id);
				putDuration(&instanceVar->reply, u->interval);
				putU32(&instanceVar->reply, u->lifetime);
				putU32(&instanceVar->reply, u->keepAlive);
				opcuaTraceActivity(instanceVar->inst_id, 381U);
				createSubscription_result = Good;
			}
		}
	}
	return createSubscription_result;
}


uint32_t modifySubscription(OPCUA_INSTANCEDATA_T * const instanceVar)
{
	SUBSCRIPTION_INSTANCEDATA_T *u = NULL;
	uint32_t id = 0U;
	uint32_t problem = Good;
	double interval = 0.0;
	uint32_t lives = 0U;
	uint32_t alive = 0U;
	uint32_t most = 0U;
	uint8_t priority = 0U;

	uint32_t modifySubscription_result;

	opcuaTraceActivity(instanceVar->inst_id, 382U);
	id = getU32(&instanceVar->request);
	interval = getDouble(&instanceVar->request);
	lives = getU32(&instanceVar->request);
	alive = getU32(&instanceVar->request);
	most = getU32(&instanceVar->request);
	priority = getU8(&instanceVar->request);
	if (instanceVar->request.bad) {
		opcuaTraceActivity(instanceVar->inst_id, 383U);
		opcuaTraceActivity(instanceVar->inst_id, 389U);
		modifySubscription_result = BadDecodingError;
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 384U);
		problem = askSession(instanceVar, evRequest);
		if (problem != Good) {
			opcuaTraceActivity(instanceVar->inst_id, 385U);
			opcuaTraceActivity(instanceVar->inst_id, 389U);
			modifySubscription_result = problem;
		} else {
			opcuaTraceActivity(instanceVar->inst_id, 386U);
			u = findSubscription(instanceVar->authToken, id);
			if (u == NULL) {
				opcuaTraceActivity(instanceVar->inst_id, 387U);
				opcuaTraceActivity(instanceVar->inst_id, 389U);
				modifySubscription_result = BadSubscriptionIdInvalid;
			} else {
				opcuaTraceActivity(instanceVar->inst_id, 388U);
				u->lifetimeLeft = u->lifetime;
				u->most = most;
				u->priority = priority;
				setTimes(u, interval, lives, alive);
				u->lifetimeLeft = u->lifetime;
				u->keepAliveLeft = u->keepAlive;
				dispatchSubscription(u, evModify);
				beginReply(instanceVar, MODIFY_SUBSCRIPTION_RESPONSE, Good);
				putDuration(&instanceVar->reply, u->interval);
				putU32(&instanceVar->reply, u->lifetime);
				putU32(&instanceVar->reply, u->keepAlive);
				opcuaTraceActivity(instanceVar->inst_id, 389U);
				modifySubscription_result = Good;
			}
		}
	}
	return modifySubscription_result;
}


uint32_t setPublishingMode(OPCUA_INSTANCEDATA_T * const instanceVar)
{
	SUBSCRIPTION_INSTANCEDATA_T *u = NULL;
	uint32_t problem = Good;
	bool enabled = false;
	uint32_t left = 0U;

	uint32_t setPublishingMode_result;

	opcuaTraceActivity(instanceVar->inst_id, 390U);
	enabled = getU8(&instanceVar->request) != 0U;
	left = getU32(&instanceVar->request);
	if (instanceVar->request.bad) {
		opcuaTraceActivity(instanceVar->inst_id, 391U);
		opcuaTraceActivity(instanceVar->inst_id, 405U);
		setPublishingMode_result = BadDecodingError;
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 392U);
		problem = askSession(instanceVar, evRequest);
		if (problem != Good) {
			opcuaTraceActivity(instanceVar->inst_id, 393U);
			opcuaTraceActivity(instanceVar->inst_id, 405U);
			setPublishingMode_result = problem;
		} else {
			opcuaTraceActivity(instanceVar->inst_id, 394U);
			if (left == 0U || left == NULL_LENGTH) {
				opcuaTraceActivity(instanceVar->inst_id, 395U);
				opcuaTraceActivity(instanceVar->inst_id, 405U);
				setPublishingMode_result = BadNothingToDo;
			} else {
				opcuaTraceActivity(instanceVar->inst_id, 396U);
				if (left > SUBSCRIPTION_CALLS_MAX) {
					opcuaTraceActivity(instanceVar->inst_id, 397U);
					opcuaTraceActivity(instanceVar->inst_id, 405U);
					setPublishingMode_result = BadTooManyOperations;
				} else {
					opcuaTraceActivity(instanceVar->inst_id, 398U);
					if (instanceVar->request.bad || left > (instanceVar->request.size - instanceVar->request.at) / 4U) {
						opcuaTraceActivity(instanceVar->inst_id, 399U);
						opcuaTraceActivity(instanceVar->inst_id, 405U);
						setPublishingMode_result = BadDecodingError;
					} else {
						opcuaTraceActivity(instanceVar->inst_id, 400U);
						beginReply(instanceVar, SET_PUBLISHING_MODE_RESPONSE, Good);
						putU32(&instanceVar->reply, left);
						while (!(left == 0U)) {
							opcuaTraceActivity(instanceVar->inst_id, 402U);
							left--;
							u = findSubscription(instanceVar->authToken, getU32(&instanceVar->request));
							if (u == NULL) {
								opcuaTraceActivity(instanceVar->inst_id, 403U);
								putU32(&instanceVar->reply, BadSubscriptionIdInvalid);
							} else {
								opcuaTraceActivity(instanceVar->inst_id, 404U);
								u->enabled = enabled;
								u->more = false;
								u->lifetimeLeft = u->lifetime;
								putU32(&instanceVar->reply, Good);
							}
						}
						opcuaTraceActivity(instanceVar->inst_id, 401U);
						putNullString(&instanceVar->reply);
						opcuaTraceActivity(instanceVar->inst_id, 405U);
						setPublishingMode_result = Good;
					}
				}
			}
		}
	}
	return setPublishingMode_result;
}


uint32_t deleteSubscriptions(OPCUA_INSTANCEDATA_T * const instanceVar)
{
	SUBSCRIPTION_INSTANCEDATA_T *u = NULL;
	uint32_t problem = Good;
	uint32_t left = 0U;

	uint32_t deleteSubscriptions_result;

	opcuaTraceActivity(instanceVar->inst_id, 406U);
	left = getU32(&instanceVar->request);
	if (instanceVar->request.bad) {
		opcuaTraceActivity(instanceVar->inst_id, 407U);
		opcuaTraceActivity(instanceVar->inst_id, 421U);
		deleteSubscriptions_result = BadDecodingError;
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 408U);
		problem = askSession(instanceVar, evRequest);
		if (problem != Good) {
			opcuaTraceActivity(instanceVar->inst_id, 409U);
			opcuaTraceActivity(instanceVar->inst_id, 421U);
			deleteSubscriptions_result = problem;
		} else {
			opcuaTraceActivity(instanceVar->inst_id, 410U);
			if (left == 0U || left == NULL_LENGTH) {
				opcuaTraceActivity(instanceVar->inst_id, 411U);
				opcuaTraceActivity(instanceVar->inst_id, 421U);
				deleteSubscriptions_result = BadNothingToDo;
			} else {
				opcuaTraceActivity(instanceVar->inst_id, 412U);
				if (left > SUBSCRIPTION_CALLS_MAX) {
					opcuaTraceActivity(instanceVar->inst_id, 413U);
					opcuaTraceActivity(instanceVar->inst_id, 421U);
					deleteSubscriptions_result = BadTooManyOperations;
				} else {
					opcuaTraceActivity(instanceVar->inst_id, 414U);
					if (instanceVar->request.bad || left > (instanceVar->request.size - instanceVar->request.at) / 4U) {
						opcuaTraceActivity(instanceVar->inst_id, 415U);
						opcuaTraceActivity(instanceVar->inst_id, 421U);
						deleteSubscriptions_result = BadDecodingError;
					} else {
						opcuaTraceActivity(instanceVar->inst_id, 416U);
						beginReply(instanceVar, DELETE_SUBSCRIPTIONS_RESPONSE, Good);
						putU32(&instanceVar->reply, left);
						while (!(left == 0U)) {
							opcuaTraceActivity(instanceVar->inst_id, 418U);
							left--;
							u = findSubscription(instanceVar->authToken, getU32(&instanceVar->request));
							if (u == NULL) {
								opcuaTraceActivity(instanceVar->inst_id, 419U);
								putU32(&instanceVar->reply, BadSubscriptionIdInvalid);
							} else {
								opcuaTraceActivity(instanceVar->inst_id, 420U);
								dispatchSubscription(u, evStop);
								putU32(&instanceVar->reply, Good);
							}
						}
						opcuaTraceActivity(instanceVar->inst_id, 417U);
						putNullString(&instanceVar->reply);
						opcuaTraceActivity(instanceVar->inst_id, 421U);
						deleteSubscriptions_result = Good;
					}
				}
			}
		}
	}
	return deleteSubscriptions_result;
}


uint32_t publish(OPCUA_INSTANCEDATA_T * const instanceVar)
{
	PUBLISH_T p;
	uint32_t start = 0U;
	uint32_t i = 0U;
	uint32_t problem = Good;
	uint32_t id = 0U;

	uint32_t publish_result;

	opcuaTraceActivity(instanceVar->inst_id, 422U);
	p.ackCount = getCount(&instanceVar->request);
	start = instanceVar->request.at;
	if (p.ackCount > ACK_MAX) {
		opcuaTraceActivity(instanceVar->inst_id, 423U);
		opcuaTraceActivity(instanceVar->inst_id, 433U);
		publish_result = BadTooManyOperations;
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 424U);
		skipBytes(&instanceVar->request, 8U * p.ackCount);
		if (instanceVar->request.bad) {
			opcuaTraceActivity(instanceVar->inst_id, 425U);
			opcuaTraceActivity(instanceVar->inst_id, 433U);
			publish_result = BadDecodingError;
		} else {
			opcuaTraceActivity(instanceVar->inst_id, 426U);
			problem = askSession(instanceVar, evRequest);
			if (problem != Good) {
				opcuaTraceActivity(instanceVar->inst_id, 427U);
				opcuaTraceActivity(instanceVar->inst_id, 433U);
				publish_result = problem;
			} else {
				opcuaTraceActivity(instanceVar->inst_id, 428U);
				if (!hasSubscription(instanceVar->authToken)) {
					opcuaTraceActivity(instanceVar->inst_id, 429U);
					opcuaTraceActivity(instanceVar->inst_id, 433U);
					publish_result = BadNoSubscription;
				} else {
					opcuaTraceActivity(instanceVar->inst_id, 430U);
					instanceVar->request.at = start;
					while (i < p.ackCount) {
						opcuaTraceActivity(instanceVar->inst_id, 431U);
						id = getU32(&instanceVar->request);
						(void)getU32(&instanceVar->request); /* its sequence number */
						p.acks[i] = findSubscription(instanceVar->authToken, id) != NULL ? GoodRetransmissionQueueNotSupported : BadSubscriptionIdInvalid;
						i++;
					}
					opcuaTraceActivity(instanceVar->inst_id, 432U);
					p.channel = instanceVar->channelId;
					p.id = instanceVar->requestId;
					p.handle = instanceVar->requestHandle;
					p.limited = instanceVar->patience != 0U && instanceVar->patience < 0x80000000U;
					p.deadline = clockMs() + instanceVar->patience;
					addPublish(&findSession(instanceVar->authToken)->requests, &p);
					opcuaTraceActivity(instanceVar->inst_id, 433U);
					publish_result = LATER;
				}
			}
		}
	}
	return publish_result;
}


uint32_t republish(OPCUA_INSTANCEDATA_T * const instanceVar)
{
	SUBSCRIPTION_INSTANCEDATA_T *u = NULL;
	uint32_t id = 0U;
	uint32_t problem = Good;

	uint32_t republish_result;

	opcuaTraceActivity(instanceVar->inst_id, 434U);
	id = getU32(&instanceVar->request);
	(void)getU32(&instanceVar->request); /* the sequence number */
	if (instanceVar->request.bad) {
		opcuaTraceActivity(instanceVar->inst_id, 435U);
		opcuaTraceActivity(instanceVar->inst_id, 441U);
		republish_result = BadDecodingError;
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 436U);
		problem = askSession(instanceVar, evRequest);
		if (problem != Good) {
			opcuaTraceActivity(instanceVar->inst_id, 437U);
			opcuaTraceActivity(instanceVar->inst_id, 441U);
			republish_result = problem;
		} else {
			opcuaTraceActivity(instanceVar->inst_id, 438U);
			u = findSubscription(instanceVar->authToken, id);
			if (u == NULL) {
				opcuaTraceActivity(instanceVar->inst_id, 439U);
				opcuaTraceActivity(instanceVar->inst_id, 441U);
				republish_result = BadSubscriptionIdInvalid;
			} else {
				opcuaTraceActivity(instanceVar->inst_id, 440U);
				u->lifetimeLeft = u->lifetime;
				opcuaTraceActivity(instanceVar->inst_id, 441U);
				republish_result = BadMessageNotAvailable;
			}
		}
	}
	return republish_result;
}


uint32_t createItems(OPCUA_INSTANCEDATA_T * const instanceVar)
{
	SUBSCRIPTION_INSTANCEDATA_T *u = NULL;
	uint32_t id = 0U;
	uint32_t problem = Good;
	uint32_t left = 0U;
	uint32_t start = 0U;

	uint32_t createItems_result;

	opcuaTraceActivity(instanceVar->inst_id, 442U);
	id = getU32(&instanceVar->request);
	instanceVar->stamps = getU32(&instanceVar->request);
	left = getU32(&instanceVar->request);
	if (instanceVar->request.bad) {
		opcuaTraceActivity(instanceVar->inst_id, 443U);
		opcuaTraceActivity(instanceVar->inst_id, 463U);
		createItems_result = BadDecodingError;
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 444U);
		problem = askSession(instanceVar, evRequest);
		if (problem != Good) {
			opcuaTraceActivity(instanceVar->inst_id, 445U);
			opcuaTraceActivity(instanceVar->inst_id, 463U);
			createItems_result = problem;
		} else {
			opcuaTraceActivity(instanceVar->inst_id, 446U);
			u = findSubscription(instanceVar->authToken, id);
			if (u == NULL) {
				opcuaTraceActivity(instanceVar->inst_id, 447U);
				opcuaTraceActivity(instanceVar->inst_id, 463U);
				createItems_result = BadSubscriptionIdInvalid;
			} else {
				opcuaTraceActivity(instanceVar->inst_id, 448U);
				u->lifetimeLeft = u->lifetime;
				if (instanceVar->stamps > 3U) {
					opcuaTraceActivity(instanceVar->inst_id, 449U);
					opcuaTraceActivity(instanceVar->inst_id, 463U);
					createItems_result = BadTimestampsToReturnInvalid;
				} else {
					opcuaTraceActivity(instanceVar->inst_id, 450U);
					if (left == 0U || left == NULL_LENGTH) {
						opcuaTraceActivity(instanceVar->inst_id, 451U);
						opcuaTraceActivity(instanceVar->inst_id, 463U);
						createItems_result = BadNothingToDo;
					} else {
						opcuaTraceActivity(instanceVar->inst_id, 452U);
						if (left > ITEM_MAX) {
							opcuaTraceActivity(instanceVar->inst_id, 453U);
							opcuaTraceActivity(instanceVar->inst_id, 463U);
							createItems_result = BadTooManyOperations;
						} else {
							opcuaTraceActivity(instanceVar->inst_id, 454U);
							start = instanceVar->request.at;
							skipCreateItems(&instanceVar->request, left);
							if (instanceVar->request.bad) {
								opcuaTraceActivity(instanceVar->inst_id, 455U);
								opcuaTraceActivity(instanceVar->inst_id, 463U);
								createItems_result = BadDecodingError;
							} else {
								opcuaTraceActivity(instanceVar->inst_id, 456U);
								if (left * ITEM_CREATED_SIZE + RESULTS_AT > instanceVar->sendSize) {
									opcuaTraceActivity(instanceVar->inst_id, 457U);
									opcuaTraceActivity(instanceVar->inst_id, 463U);
									createItems_result = BadResponseTooLarge;
								} else {
									opcuaTraceActivity(instanceVar->inst_id, 458U);
									instanceVar->request.at = start;
									beginReply(instanceVar, CREATE_ITEMS_RESPONSE, Good);
									putU32(&instanceVar->reply, left);
									while (!(left == 0U)) {
										opcuaTraceActivity(instanceVar->inst_id, 460U);
										left--;
										problem = createItem(instanceVar, u->inst_id, u->interval);
										if (problem == Good) {
											opcuaTraceActivity(instanceVar->inst_id, 461U);
										} else {
											opcuaTraceActivity(instanceVar->inst_id, 462U);
											putNoItem(&instanceVar->reply, problem, true);
										}
									}
									opcuaTraceActivity(instanceVar->inst_id, 459U);
									putNullString(&instanceVar->reply);
									opcuaTraceActivity(instanceVar->inst_id, 463U);
									createItems_result = Good;
								}
							}
						}
					}
				}
			}
		}
	}
	return createItems_result;
}


uint32_t createItem(OPCUA_INSTANCEDATA_T * const instanceVar, uint8_t subscription, uint32_t publishing)
{
	const NODE_T *node = NULL;
	uint32_t attribute = 0U;
	uint32_t mode = 0U;
	bool part = false;
	WISHES_T wishes;
	uint32_t problem = Good;
	ITEM_T *item = NULL;

	uint32_t createItem_result;

	opcuaTraceActivity(instanceVar->inst_id, 464U);
	node = findNode(getNodeId(&instanceVar->request));
	attribute = getU32(&instanceVar->request);
	part = getRange(&instanceVar->request);
	skipQualifiedName(&instanceVar->request); /* the encoding: there is only one */
	mode = getU32(&instanceVar->request);
	getWishes(&instanceVar->request, &wishes);
	problem = checkFilter(&wishes, attribute);
	if (node == NULL) {
		opcuaTraceActivity(instanceVar->inst_id, 465U);
		opcuaTraceActivity(instanceVar->inst_id, 477U);
		createItem_result = BadNodeIdUnknown;
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 466U);
		if (!hasAttribute(node, attribute)) {
			opcuaTraceActivity(instanceVar->inst_id, 467U);
			opcuaTraceActivity(instanceVar->inst_id, 477U);
			createItem_result = BadAttributeIdInvalid;
		} else {
			opcuaTraceActivity(instanceVar->inst_id, 468U);
			if (part) {
				opcuaTraceActivity(instanceVar->inst_id, 469U);
				opcuaTraceActivity(instanceVar->inst_id, 477U);
				createItem_result = BadIndexRangeInvalid;
			} else {
				opcuaTraceActivity(instanceVar->inst_id, 470U);
				if (mode >= MODE_COUNT) {
					opcuaTraceActivity(instanceVar->inst_id, 471U);
					opcuaTraceActivity(instanceVar->inst_id, 477U);
					createItem_result = BadMonitoringModeInvalid;
				} else {
					opcuaTraceActivity(instanceVar->inst_id, 472U);
					if (problem != Good) {
						opcuaTraceActivity(instanceVar->inst_id, 473U);
						opcuaTraceActivity(instanceVar->inst_id, 477U);
						createItem_result = problem;
					} else {
						opcuaTraceActivity(instanceVar->inst_id, 474U);
						item = addItem(subscription);
						if (item == NULL) {
							opcuaTraceActivity(instanceVar->inst_id, 475U);
							opcuaTraceActivity(instanceVar->inst_id, 477U);
							createItem_result = BadTooManyMonitoredItems;
						} else {
							opcuaTraceActivity(instanceVar->inst_id, 476U);
							item->node = node;
							item->attribute = attribute;
							item->stamps = instanceVar->stamps;
							setWishes(item, &wishes, publishing);
							setMode(item, mode);
							putItemResult(&instanceVar->reply, item, true);
							opcuaTraceActivity(instanceVar->inst_id, 477U);
							createItem_result = Good;
						}
					}
				}
			}
		}
	}
	return createItem_result;
}


uint32_t modifyItems(OPCUA_INSTANCEDATA_T * const instanceVar)
{
	SUBSCRIPTION_INSTANCEDATA_T *u = NULL;
	uint32_t id = 0U;
	uint32_t problem = Good;
	uint32_t left = 0U;
	uint32_t start = 0U;

	uint32_t modifyItems_result;

	opcuaTraceActivity(instanceVar->inst_id, 478U);
	id = getU32(&instanceVar->request);
	instanceVar->stamps = getU32(&instanceVar->request);
	left = getU32(&instanceVar->request);
	if (instanceVar->request.bad) {
		opcuaTraceActivity(instanceVar->inst_id, 479U);
		opcuaTraceActivity(instanceVar->inst_id, 499U);
		modifyItems_result = BadDecodingError;
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 480U);
		problem = askSession(instanceVar, evRequest);
		if (problem != Good) {
			opcuaTraceActivity(instanceVar->inst_id, 481U);
			opcuaTraceActivity(instanceVar->inst_id, 499U);
			modifyItems_result = problem;
		} else {
			opcuaTraceActivity(instanceVar->inst_id, 482U);
			u = findSubscription(instanceVar->authToken, id);
			if (u == NULL) {
				opcuaTraceActivity(instanceVar->inst_id, 483U);
				opcuaTraceActivity(instanceVar->inst_id, 499U);
				modifyItems_result = BadSubscriptionIdInvalid;
			} else {
				opcuaTraceActivity(instanceVar->inst_id, 484U);
				u->lifetimeLeft = u->lifetime;
				if (instanceVar->stamps > 3U) {
					opcuaTraceActivity(instanceVar->inst_id, 485U);
					opcuaTraceActivity(instanceVar->inst_id, 499U);
					modifyItems_result = BadTimestampsToReturnInvalid;
				} else {
					opcuaTraceActivity(instanceVar->inst_id, 486U);
					if (left == 0U || left == NULL_LENGTH) {
						opcuaTraceActivity(instanceVar->inst_id, 487U);
						opcuaTraceActivity(instanceVar->inst_id, 499U);
						modifyItems_result = BadNothingToDo;
					} else {
						opcuaTraceActivity(instanceVar->inst_id, 488U);
						if (left > ITEM_MAX) {
							opcuaTraceActivity(instanceVar->inst_id, 489U);
							opcuaTraceActivity(instanceVar->inst_id, 499U);
							modifyItems_result = BadTooManyOperations;
						} else {
							opcuaTraceActivity(instanceVar->inst_id, 490U);
							start = instanceVar->request.at;
							skipModifyItems(&instanceVar->request, left);
							if (instanceVar->request.bad) {
								opcuaTraceActivity(instanceVar->inst_id, 491U);
								opcuaTraceActivity(instanceVar->inst_id, 499U);
								modifyItems_result = BadDecodingError;
							} else {
								opcuaTraceActivity(instanceVar->inst_id, 492U);
								if (left * ITEM_MODIFIED_SIZE + RESULTS_AT > instanceVar->sendSize) {
									opcuaTraceActivity(instanceVar->inst_id, 493U);
									opcuaTraceActivity(instanceVar->inst_id, 499U);
									modifyItems_result = BadResponseTooLarge;
								} else {
									opcuaTraceActivity(instanceVar->inst_id, 494U);
									instanceVar->request.at = start;
									beginReply(instanceVar, MODIFY_ITEMS_RESPONSE, Good);
									putU32(&instanceVar->reply, left);
									while (!(left == 0U)) {
										opcuaTraceActivity(instanceVar->inst_id, 496U);
										left--;
										problem = modifyItem(instanceVar, u->inst_id, u->interval);
										if (problem == Good) {
											opcuaTraceActivity(instanceVar->inst_id, 497U);
										} else {
											opcuaTraceActivity(instanceVar->inst_id, 498U);
											putNoItem(&instanceVar->reply, problem, false);
										}
									}
									opcuaTraceActivity(instanceVar->inst_id, 495U);
									putNullString(&instanceVar->reply);
									opcuaTraceActivity(instanceVar->inst_id, 499U);
									modifyItems_result = Good;
								}
							}
						}
					}
				}
			}
		}
	}
	return modifyItems_result;
}


uint32_t modifyItem(OPCUA_INSTANCEDATA_T * const instanceVar, uint8_t subscription, uint32_t publishing)
{
	WISHES_T wishes;
	uint32_t problem = Good;
	ITEM_T *item = NULL;

	uint32_t modifyItem_result;

	opcuaTraceActivity(instanceVar->inst_id, 500U);
	item = findItem(subscription, getU32(&instanceVar->request));
	getWishes(&instanceVar->request, &wishes);
	if (item == NULL) {
		opcuaTraceActivity(instanceVar->inst_id, 501U);
		opcuaTraceActivity(instanceVar->inst_id, 505U);
		modifyItem_result = BadMonitoredItemIdInvalid;
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 502U);
		problem = checkFilter(&wishes, item->attribute);
		if (problem != Good) {
			opcuaTraceActivity(instanceVar->inst_id, 503U);
			opcuaTraceActivity(instanceVar->inst_id, 505U);
			modifyItem_result = problem;
		} else {
			opcuaTraceActivity(instanceVar->inst_id, 504U);
			item->stamps = instanceVar->stamps;
			setWishes(item, &wishes, publishing);
			putItemResult(&instanceVar->reply, item, false);
			opcuaTraceActivity(instanceVar->inst_id, 505U);
			modifyItem_result = Good;
		}
	}
	return modifyItem_result;
}


uint32_t setMonitoringMode(OPCUA_INSTANCEDATA_T * const instanceVar)
{
	SUBSCRIPTION_INSTANCEDATA_T *u = NULL;
	uint32_t id = 0U;
	uint32_t problem = Good;
	ITEM_T *item = NULL;
	uint32_t mode = 0U;
	uint32_t left = 0U;

	uint32_t setMonitoringMode_result;

	opcuaTraceActivity(instanceVar->inst_id, 506U);
	id = getU32(&instanceVar->request);
	mode = getU32(&instanceVar->request);
	left = getU32(&instanceVar->request);
	if (instanceVar->request.bad) {
		opcuaTraceActivity(instanceVar->inst_id, 507U);
		opcuaTraceActivity(instanceVar->inst_id, 525U);
		setMonitoringMode_result = BadDecodingError;
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 508U);
		problem = askSession(instanceVar, evRequest);
		if (problem != Good) {
			opcuaTraceActivity(instanceVar->inst_id, 509U);
			opcuaTraceActivity(instanceVar->inst_id, 525U);
			setMonitoringMode_result = problem;
		} else {
			opcuaTraceActivity(instanceVar->inst_id, 510U);
			u = findSubscription(instanceVar->authToken, id);
			if (u == NULL) {
				opcuaTraceActivity(instanceVar->inst_id, 511U);
				opcuaTraceActivity(instanceVar->inst_id, 525U);
				setMonitoringMode_result = BadSubscriptionIdInvalid;
			} else {
				opcuaTraceActivity(instanceVar->inst_id, 512U);
				u->lifetimeLeft = u->lifetime;
				if (mode >= MODE_COUNT) {
					opcuaTraceActivity(instanceVar->inst_id, 513U);
					opcuaTraceActivity(instanceVar->inst_id, 525U);
					setMonitoringMode_result = BadMonitoringModeInvalid;
				} else {
					opcuaTraceActivity(instanceVar->inst_id, 514U);
					if (left == 0U || left == NULL_LENGTH) {
						opcuaTraceActivity(instanceVar->inst_id, 515U);
						opcuaTraceActivity(instanceVar->inst_id, 525U);
						setMonitoringMode_result = BadNothingToDo;
					} else {
						opcuaTraceActivity(instanceVar->inst_id, 516U);
						if (left > ITEM_MAX) {
							opcuaTraceActivity(instanceVar->inst_id, 517U);
							opcuaTraceActivity(instanceVar->inst_id, 525U);
							setMonitoringMode_result = BadTooManyOperations;
						} else {
							opcuaTraceActivity(instanceVar->inst_id, 518U);
							if (instanceVar->request.bad || left > (instanceVar->request.size - instanceVar->request.at) / 4U) {
								opcuaTraceActivity(instanceVar->inst_id, 519U);
								opcuaTraceActivity(instanceVar->inst_id, 525U);
								setMonitoringMode_result = BadDecodingError;
							} else {
								opcuaTraceActivity(instanceVar->inst_id, 520U);
								beginReply(instanceVar, SET_MONITORING_MODE_RESPONSE, Good);
								putU32(&instanceVar->reply, left);
								while (!(left == 0U)) {
									opcuaTraceActivity(instanceVar->inst_id, 522U);
									left--;
									item = findItem(u->inst_id, getU32(&instanceVar->request));
									if (item == NULL) {
										opcuaTraceActivity(instanceVar->inst_id, 523U);
										putU32(&instanceVar->reply, BadMonitoredItemIdInvalid);
									} else {
										opcuaTraceActivity(instanceVar->inst_id, 524U);
										setMode(item, mode);
										putU32(&instanceVar->reply, Good);
									}
								}
								opcuaTraceActivity(instanceVar->inst_id, 521U);
								putNullString(&instanceVar->reply);
								opcuaTraceActivity(instanceVar->inst_id, 525U);
								setMonitoringMode_result = Good;
							}
						}
					}
				}
			}
		}
	}
	return setMonitoringMode_result;
}


uint32_t deleteItems(OPCUA_INSTANCEDATA_T * const instanceVar)
{
	SUBSCRIPTION_INSTANCEDATA_T *u = NULL;
	uint32_t id = 0U;
	uint32_t problem = Good;
	ITEM_T *item = NULL;
	uint32_t left = 0U;

	uint32_t deleteItems_result;

	opcuaTraceActivity(instanceVar->inst_id, 526U);
	id = getU32(&instanceVar->request);
	left = getU32(&instanceVar->request);
	if (instanceVar->request.bad) {
		opcuaTraceActivity(instanceVar->inst_id, 527U);
		opcuaTraceActivity(instanceVar->inst_id, 543U);
		deleteItems_result = BadDecodingError;
	} else {
		opcuaTraceActivity(instanceVar->inst_id, 528U);
		problem = askSession(instanceVar, evRequest);
		if (problem != Good) {
			opcuaTraceActivity(instanceVar->inst_id, 529U);
			opcuaTraceActivity(instanceVar->inst_id, 543U);
			deleteItems_result = problem;
		} else {
			opcuaTraceActivity(instanceVar->inst_id, 530U);
			u = findSubscription(instanceVar->authToken, id);
			if (u == NULL) {
				opcuaTraceActivity(instanceVar->inst_id, 531U);
				opcuaTraceActivity(instanceVar->inst_id, 543U);
				deleteItems_result = BadSubscriptionIdInvalid;
			} else {
				opcuaTraceActivity(instanceVar->inst_id, 532U);
				u->lifetimeLeft = u->lifetime;
				if (left == 0U || left == NULL_LENGTH) {
					opcuaTraceActivity(instanceVar->inst_id, 533U);
					opcuaTraceActivity(instanceVar->inst_id, 543U);
					deleteItems_result = BadNothingToDo;
				} else {
					opcuaTraceActivity(instanceVar->inst_id, 534U);
					if (left > ITEM_MAX) {
						opcuaTraceActivity(instanceVar->inst_id, 535U);
						opcuaTraceActivity(instanceVar->inst_id, 543U);
						deleteItems_result = BadTooManyOperations;
					} else {
						opcuaTraceActivity(instanceVar->inst_id, 536U);
						if (instanceVar->request.bad || left > (instanceVar->request.size - instanceVar->request.at) / 4U) {
							opcuaTraceActivity(instanceVar->inst_id, 537U);
							opcuaTraceActivity(instanceVar->inst_id, 543U);
							deleteItems_result = BadDecodingError;
						} else {
							opcuaTraceActivity(instanceVar->inst_id, 538U);
							beginReply(instanceVar, DELETE_ITEMS_RESPONSE, Good);
							putU32(&instanceVar->reply, left);
							while (!(left == 0U)) {
								opcuaTraceActivity(instanceVar->inst_id, 540U);
								left--;
								item = findItem(u->inst_id, getU32(&instanceVar->request));
								if (item == NULL) {
									opcuaTraceActivity(instanceVar->inst_id, 541U);
									putU32(&instanceVar->reply, BadMonitoredItemIdInvalid);
								} else {
									opcuaTraceActivity(instanceVar->inst_id, 542U);
									removeItem(item);
									putU32(&instanceVar->reply, Good);
								}
							}
							opcuaTraceActivity(instanceVar->inst_id, 539U);
							putNullString(&instanceVar->reply);
							opcuaTraceActivity(instanceVar->inst_id, 543U);
							deleteItems_result = Good;
						}
					}
				}
			}
		}
	}
	return deleteItems_result;
}


/* end user defined functions */


void  opcua(OPCUA_INSTANCEDATA_T *instanceVar, OPCUA_EVENT_T  msg){

	OPCUA_EV_CONSUMED_FLAG_T  evConsumed = 0U;


	
	/*execute entry code of default state once to init machine */
	if(instanceVar->disconnectedEntry==1U) {

		opcuaTraceEvent(instanceVar->inst_id, 22U);

		closeConnection(instanceVar->inst_id);
		

		instanceVar->disconnectedEntry=0U;
	}



	switch (instanceVar->stateVar) {

		case Disconnected:
			if(msg==(OPCUA_EVENT_T)evConnected){
				/* Transition from Disconnected to Connected */
				evConsumed=1U;

				/* OnEntry code of state Connected */
				startConnection(instanceVar);
				instanceVar->timer[OPCUA_TM_WAITFORHELLO_0] = TS_RUNNING;
				(void)tsStart(instanceVar->timerService, instanceVar, OPCUA_TM_WAITFORHELLO_0, TS_S(10U), TS_ONCE); /* after(10s) */
				instanceVar->stateVar = Connected; /* Default in entry chain  */
				instanceVar->stateVarConnected = WaitForHello; /* Default in entry chain  */

				opcuaTraceEvent(instanceVar->inst_id, 0U);
			}else{
				/* Intentionally left blank */
			} /*end of event selection */
		break; /* end of case Disconnected  */

		case Connected:

			switch (instanceVar->stateVarConnected) {

				case WaitForHello:
					if((msg==(OPCUA_EVENT_T)OPCUA_NO_MSG)&&(instanceVar->timer[OPCUA_TM_WAITFORHELLO_0]==TS_EXPIRED)){
						instanceVar->timer[OPCUA_TM_WAITFORHELLO_0] = TS_IDLE; /* after(10s) taken */
						/* Transition from WaitForHello to Disconnected */
						evConsumed=16U;
						/* OnExit code of state WaitForHello */
						tsStop(instanceVar->timerService, instanceVar, OPCUA_TM_WAITFORHELLO_0);
						instanceVar->timer[OPCUA_TM_WAITFORHELLO_0] = TS_IDLE;


						/* OnEntry code of state Disconnected */
						closeConnection(instanceVar->inst_id);

						/* adjust state variables  */
						instanceVar->stateVar = Disconnected;
						instanceVar->stateVarConnected = WaitForHello;
						opcuaTraceEvent(instanceVar->inst_id, 8U);
					}else if(msg==(OPCUA_EVENT_T)evHello){
						evConsumed=1U;
						/* OnExit code of state WaitForHello */
						tsStop(instanceVar->timerService, instanceVar, OPCUA_TM_WAITFORHELLO_0);
						instanceVar->timer[OPCUA_TM_WAITFORHELLO_0] = TS_IDLE;

						/* Action code for transition  */
						instanceVar->verdict = checkHello(instanceVar);


						if(instanceVar->verdict == Accepted){
							/* Transition from WaitForHello to WaitForOpen */
							/* Action code for transition  */
							sendAcknowledge(instanceVar);


							/* OnEntry code of state WaitForOpen */
							instanceVar->timer[OPCUA_TM_WAITFOROPEN_0] = TS_RUNNING;
							(void)tsStart(instanceVar->timerService, instanceVar, OPCUA_TM_WAITFOROPEN_0, TS_S(10U), TS_ONCE); /* after(10s) */

							/* adjust state variables  */
							instanceVar->stateVarConnected = WaitForOpen;
							opcuaTraceEvent(instanceVar->inst_id, 10U);
						}else{
							/* Transition from WaitForHello to Disconnected */

							/* Action code for transition  */
							sendError(instanceVar);


							/* OnEntry code of state Disconnected */
							closeConnection(instanceVar->inst_id);

							/* adjust state variables  */
							instanceVar->stateVar = Disconnected;
							instanceVar->stateVarConnected = WaitForHello;
							opcuaTraceEvent(instanceVar->inst_id, 11U);
						} /*end of event selection */
					}else{
						/* Intentionally left blank */
					} /*end of event selection */
				break; /* end of case WaitForHello  */

				case WaitForOpen:
					if((msg==(OPCUA_EVENT_T)OPCUA_NO_MSG)&&(instanceVar->timer[OPCUA_TM_WAITFOROPEN_0]==TS_EXPIRED)){
						instanceVar->timer[OPCUA_TM_WAITFOROPEN_0] = TS_IDLE; /* after(10s) taken */
						/* Transition from WaitForOpen to Disconnected */
						evConsumed=16U;
						/* OnExit code of state WaitForOpen */
						tsStop(instanceVar->timerService, instanceVar, OPCUA_TM_WAITFOROPEN_0);
						instanceVar->timer[OPCUA_TM_WAITFOROPEN_0] = TS_IDLE;


						/* OnEntry code of state Disconnected */
						closeConnection(instanceVar->inst_id);

						/* adjust state variables  */
						instanceVar->stateVar = Disconnected;
						instanceVar->stateVarConnected = WaitForHello;
						opcuaTraceEvent(instanceVar->inst_id, 8U);
					}else if(msg==(OPCUA_EVENT_T)evOpen){
						evConsumed=1U;
						/* OnExit code of state WaitForOpen */
						tsStop(instanceVar->timerService, instanceVar, OPCUA_TM_WAITFOROPEN_0);
						instanceVar->timer[OPCUA_TM_WAITFOROPEN_0] = TS_IDLE;

						/* Action code for transition  */
						instanceVar->verdict = checkOpen(instanceVar);


						if(instanceVar->verdict == Accepted){
							/* Transition from WaitForOpen to Open */
							/* Action code for transition  */
							grantToken(instanceVar); sendOpenResponse(instanceVar);


							/* OnEntry code of state Open */
							instanceVar->timer[OPCUA_TM_OPEN_0] = TS_RUNNING;
							(void)tsStart(instanceVar->timerService, instanceVar, OPCUA_TM_OPEN_0, tsMs(instanceVar->channelLife), TS_ONCE); /* after(channelLife ms) */
							instanceVar->stateVarConnected = Open; /* Default in entry chain  */
							instanceVar->stateVarOpen = Ready; /* Default in entry chain  */

							opcuaTraceEvent(instanceVar->inst_id, 12U);
						}else if(instanceVar->verdict == Faulted){
							/* Transition from WaitForOpen to Disconnected */

							/* Action code for transition  */
							sendOpenFault(instanceVar);


							/* OnEntry code of state Disconnected */
							closeConnection(instanceVar->inst_id);

							/* adjust state variables  */
							instanceVar->stateVar = Disconnected;
							instanceVar->stateVarConnected = WaitForHello;
							opcuaTraceEvent(instanceVar->inst_id, 13U);
						}else{
							/* Transition from WaitForOpen to Disconnected */

							/* Action code for transition  */
							sendError(instanceVar);


							/* OnEntry code of state Disconnected */
							closeConnection(instanceVar->inst_id);

							/* adjust state variables  */
							instanceVar->stateVar = Disconnected;
							instanceVar->stateVarConnected = WaitForHello;
							opcuaTraceEvent(instanceVar->inst_id, 14U);
						} /*end of event selection */
					}else{
						/* Intentionally left blank */
					} /*end of event selection */
				break; /* end of case WaitForOpen  */

				case Open:

					switch (instanceVar->stateVarOpen) {

						case Ready:
							if(msg==(OPCUA_EVENT_T)evMessage){
								evConsumed=1U;

								/* Action code for transition  */
								instanceVar->verdict = checkMessage(instanceVar);


								if(instanceVar->verdict == Accepted){
									/* Transition from Ready to Ready */
									/* Action code for transition  */
									handleService(instanceVar);



									/* adjust state variables  */
									instanceVar->stateVarOpen = Ready;
									opcuaTraceEvent(instanceVar->inst_id, 15U);
								}else if(instanceVar->verdict == Faulted){
									/* Transition from Ready to Ready */
									/* Action code for transition  */
									sendFault(instanceVar, instanceVar->error);



									/* adjust state variables  */
									instanceVar->stateVarOpen = Ready;
									opcuaTraceEvent(instanceVar->inst_id, 16U);
								}else if(instanceVar->verdict == Ignored){
									/* Transition from Ready to Ready */

									/* adjust state variables  */
									instanceVar->stateVarOpen = Ready;
									opcuaTraceEvent(instanceVar->inst_id, 17U);
								}else{
									/* Transition from Ready to Disconnected */
									/* OnExit code of state Open */
									tsStop(instanceVar->timerService, instanceVar, OPCUA_TM_OPEN_0);
									instanceVar->timer[OPCUA_TM_OPEN_0] = TS_IDLE;


									/* Action code for transition  */
									sendError(instanceVar);


									/* OnEntry code of state Disconnected */
									closeConnection(instanceVar->inst_id);

									/* adjust state variables  */
									instanceVar->stateVar = Disconnected;
									instanceVar->stateVarConnected = WaitForHello;
									instanceVar->stateVarOpen = Ready;
									opcuaTraceEvent(instanceVar->inst_id, 18U);
								} /*end of event selection */
							}else if(msg==(OPCUA_EVENT_T)evOpen){
								evConsumed=1U;

								/* Action code for transition  */
								instanceVar->verdict = checkOpen(instanceVar);


								if(instanceVar->verdict == Accepted){
									/* Transition from Ready to Open */
									/* OnExit code of state Open */
									tsStop(instanceVar->timerService, instanceVar, OPCUA_TM_OPEN_0);
									instanceVar->timer[OPCUA_TM_OPEN_0] = TS_IDLE;

									/* Action code for transition  */
									grantToken(instanceVar); sendOpenResponse(instanceVar);


									/* OnEntry code of state Open */
									instanceVar->timer[OPCUA_TM_OPEN_0] = TS_RUNNING;
									(void)tsStart(instanceVar->timerService, instanceVar, OPCUA_TM_OPEN_0, tsMs(instanceVar->channelLife), TS_ONCE); /* after(channelLife ms) */
									instanceVar->stateVarConnected = Open; /* Default in entry chain  */
									instanceVar->stateVarOpen = Ready; /* Default in entry chain  */

									opcuaTraceEvent(instanceVar->inst_id, 19U);
								}else if(instanceVar->verdict == Faulted){
									/* Transition from Ready to Ready */
									/* Action code for transition  */
									sendOpenFault(instanceVar);



									/* adjust state variables  */
									instanceVar->stateVarOpen = Ready;
									opcuaTraceEvent(instanceVar->inst_id, 20U);
								}else{
									/* Transition from Ready to Disconnected */
									/* OnExit code of state Open */
									tsStop(instanceVar->timerService, instanceVar, OPCUA_TM_OPEN_0);
									instanceVar->timer[OPCUA_TM_OPEN_0] = TS_IDLE;


									/* Action code for transition  */
									sendError(instanceVar);


									/* OnEntry code of state Disconnected */
									closeConnection(instanceVar->inst_id);

									/* adjust state variables  */
									instanceVar->stateVar = Disconnected;
									instanceVar->stateVarConnected = WaitForHello;
									instanceVar->stateVarOpen = Ready;
									opcuaTraceEvent(instanceVar->inst_id, 21U);
								} /*end of event selection */
							}else{
								/* Intentionally left blank */
							} /*end of event selection */
						break; /* end of case Ready  */

						default:
							/* Intentionally left blank */
						break;
					} /* end switch Open */

					/* Check if event was already processed  */
					if(evConsumed==0U){

						if((msg==(OPCUA_EVENT_T)OPCUA_NO_MSG)&&(instanceVar->timer[OPCUA_TM_OPEN_0]==TS_EXPIRED)){
							instanceVar->timer[OPCUA_TM_OPEN_0] = TS_IDLE; /* after(channelLife ms) taken */
							/* Transition from Open to Disconnected */
							evConsumed=16U;
							
							tsStop(instanceVar->timerService, instanceVar, OPCUA_TM_OPEN_0);
							instanceVar->timer[OPCUA_TM_OPEN_0] = TS_IDLE;


							/* OnEntry code of state Disconnected */
							closeConnection(instanceVar->inst_id);

							/* adjust state variables  */
							instanceVar->stateVar = Disconnected;
							opcuaTraceEvent(instanceVar->inst_id, 9U);
						}else{
							/* Intentionally left blank */
						} /*end of event selection */
					}
				break; /* end of case Open  */

				default:
					/* Intentionally left blank */
				break;
			} /* end switch Connected */

			/* Check if event was already processed  */
			if(evConsumed==0U){

				if(msg==(OPCUA_EVENT_T)evClose){
					/* Transition from Connected to Disconnected */
					evConsumed=1U;
					
					if(instanceVar->stateVarConnected==WaitForHello){
						tsStop(instanceVar->timerService, instanceVar, OPCUA_TM_WAITFORHELLO_0);
						instanceVar->timer[OPCUA_TM_WAITFORHELLO_0] = TS_IDLE;


					}else if(instanceVar->stateVarConnected==WaitForOpen){
						tsStop(instanceVar->timerService, instanceVar, OPCUA_TM_WAITFOROPEN_0);
						instanceVar->timer[OPCUA_TM_WAITFOROPEN_0] = TS_IDLE;


					}else if(instanceVar->stateVarConnected==Open){
						tsStop(instanceVar->timerService, instanceVar, OPCUA_TM_OPEN_0);
						instanceVar->timer[OPCUA_TM_OPEN_0] = TS_IDLE;

					}else {
						/* Intentionally left blank */
					};


					/* OnEntry code of state Disconnected */
					closeConnection(instanceVar->inst_id);

					/* adjust state variables  */
					instanceVar->stateVar = Disconnected;
					instanceVar->stateVarConnected = WaitForHello;
					opcuaTraceEvent(instanceVar->inst_id, 6U);
				}else if(msg==(OPCUA_EVENT_T)evClosed){
					/* Transition from Connected to Disconnected */
					evConsumed=1U;
					
					if(instanceVar->stateVarConnected==WaitForHello){
						tsStop(instanceVar->timerService, instanceVar, OPCUA_TM_WAITFORHELLO_0);
						instanceVar->timer[OPCUA_TM_WAITFORHELLO_0] = TS_IDLE;


					}else if(instanceVar->stateVarConnected==WaitForOpen){
						tsStop(instanceVar->timerService, instanceVar, OPCUA_TM_WAITFOROPEN_0);
						instanceVar->timer[OPCUA_TM_WAITFOROPEN_0] = TS_IDLE;


					}else if(instanceVar->stateVarConnected==Open){
						tsStop(instanceVar->timerService, instanceVar, OPCUA_TM_OPEN_0);
						instanceVar->timer[OPCUA_TM_OPEN_0] = TS_IDLE;

					}else {
						/* Intentionally left blank */
					};


					/* OnEntry code of state Disconnected */
					closeConnection(instanceVar->inst_id);

					/* adjust state variables  */
					instanceVar->stateVar = Disconnected;
					instanceVar->stateVarConnected = WaitForHello;
					opcuaTraceEvent(instanceVar->inst_id, 1U);
				}else if(msg==(OPCUA_EVENT_T)evDisplaced){
					/* Transition from Connected to Disconnected */
					evConsumed=1U;
					
					if(instanceVar->stateVarConnected==WaitForHello){
						tsStop(instanceVar->timerService, instanceVar, OPCUA_TM_WAITFORHELLO_0);
						instanceVar->timer[OPCUA_TM_WAITFORHELLO_0] = TS_IDLE;


					}else if(instanceVar->stateVarConnected==WaitForOpen){
						tsStop(instanceVar->timerService, instanceVar, OPCUA_TM_WAITFOROPEN_0);
						instanceVar->timer[OPCUA_TM_WAITFOROPEN_0] = TS_IDLE;


					}else if(instanceVar->stateVarConnected==Open){
						tsStop(instanceVar->timerService, instanceVar, OPCUA_TM_OPEN_0);
						instanceVar->timer[OPCUA_TM_OPEN_0] = TS_IDLE;

					}else {
						/* Intentionally left blank */
					};


					/* Action code for transition  */
					instanceVar->error = BadTcpNotEnoughResources; sendError(instanceVar);


					/* OnEntry code of state Disconnected */
					closeConnection(instanceVar->inst_id);

					/* adjust state variables  */
					instanceVar->stateVar = Disconnected;
					instanceVar->stateVarConnected = WaitForHello;
					opcuaTraceEvent(instanceVar->inst_id, 7U);
				}else if(msg==(OPCUA_EVENT_T)evHello){
					/* Transition from Connected to Disconnected */
					evConsumed=1U;
					
					if(instanceVar->stateVarConnected==WaitForHello){
						tsStop(instanceVar->timerService, instanceVar, OPCUA_TM_WAITFORHELLO_0);
						instanceVar->timer[OPCUA_TM_WAITFORHELLO_0] = TS_IDLE;


					}else if(instanceVar->stateVarConnected==WaitForOpen){
						tsStop(instanceVar->timerService, instanceVar, OPCUA_TM_WAITFOROPEN_0);
						instanceVar->timer[OPCUA_TM_WAITFOROPEN_0] = TS_IDLE;


					}else if(instanceVar->stateVarConnected==Open){
						tsStop(instanceVar->timerService, instanceVar, OPCUA_TM_OPEN_0);
						instanceVar->timer[OPCUA_TM_OPEN_0] = TS_IDLE;

					}else {
						/* Intentionally left blank */
					};


					/* Action code for transition  */
					instanceVar->error = BadTcpMessageTypeInvalid; sendError(instanceVar);


					/* OnEntry code of state Disconnected */
					closeConnection(instanceVar->inst_id);

					/* adjust state variables  */
					instanceVar->stateVar = Disconnected;
					instanceVar->stateVarConnected = WaitForHello;
					opcuaTraceEvent(instanceVar->inst_id, 3U);
				}else if(msg==(OPCUA_EVENT_T)evInvalid){
					/* Transition from Connected to Disconnected */
					evConsumed=1U;
					
					if(instanceVar->stateVarConnected==WaitForHello){
						tsStop(instanceVar->timerService, instanceVar, OPCUA_TM_WAITFORHELLO_0);
						instanceVar->timer[OPCUA_TM_WAITFORHELLO_0] = TS_IDLE;


					}else if(instanceVar->stateVarConnected==WaitForOpen){
						tsStop(instanceVar->timerService, instanceVar, OPCUA_TM_WAITFOROPEN_0);
						instanceVar->timer[OPCUA_TM_WAITFOROPEN_0] = TS_IDLE;


					}else if(instanceVar->stateVarConnected==Open){
						tsStop(instanceVar->timerService, instanceVar, OPCUA_TM_OPEN_0);
						instanceVar->timer[OPCUA_TM_OPEN_0] = TS_IDLE;

					}else {
						/* Intentionally left blank */
					};


					/* Action code for transition  */
					sendError(instanceVar);


					/* OnEntry code of state Disconnected */
					closeConnection(instanceVar->inst_id);

					/* adjust state variables  */
					instanceVar->stateVar = Disconnected;
					instanceVar->stateVarConnected = WaitForHello;
					opcuaTraceEvent(instanceVar->inst_id, 2U);
				}else if(msg==(OPCUA_EVENT_T)evMessage){
					/* Transition from Connected to Disconnected */
					evConsumed=1U;
					
					if(instanceVar->stateVarConnected==WaitForHello){
						tsStop(instanceVar->timerService, instanceVar, OPCUA_TM_WAITFORHELLO_0);
						instanceVar->timer[OPCUA_TM_WAITFORHELLO_0] = TS_IDLE;


					}else if(instanceVar->stateVarConnected==WaitForOpen){
						tsStop(instanceVar->timerService, instanceVar, OPCUA_TM_WAITFOROPEN_0);
						instanceVar->timer[OPCUA_TM_WAITFOROPEN_0] = TS_IDLE;


					}else if(instanceVar->stateVarConnected==Open){
						tsStop(instanceVar->timerService, instanceVar, OPCUA_TM_OPEN_0);
						instanceVar->timer[OPCUA_TM_OPEN_0] = TS_IDLE;

					}else {
						/* Intentionally left blank */
					};


					/* Action code for transition  */
					instanceVar->error = BadTcpMessageTypeInvalid; sendError(instanceVar);


					/* OnEntry code of state Disconnected */
					closeConnection(instanceVar->inst_id);

					/* adjust state variables  */
					instanceVar->stateVar = Disconnected;
					instanceVar->stateVarConnected = WaitForHello;
					opcuaTraceEvent(instanceVar->inst_id, 5U);
				}else if(msg==(OPCUA_EVENT_T)evOpen){
					/* Transition from Connected to Disconnected */
					evConsumed=1U;
					
					if(instanceVar->stateVarConnected==WaitForHello){
						tsStop(instanceVar->timerService, instanceVar, OPCUA_TM_WAITFORHELLO_0);
						instanceVar->timer[OPCUA_TM_WAITFORHELLO_0] = TS_IDLE;


					}else if(instanceVar->stateVarConnected==WaitForOpen){
						tsStop(instanceVar->timerService, instanceVar, OPCUA_TM_WAITFOROPEN_0);
						instanceVar->timer[OPCUA_TM_WAITFOROPEN_0] = TS_IDLE;


					}else if(instanceVar->stateVarConnected==Open){
						tsStop(instanceVar->timerService, instanceVar, OPCUA_TM_OPEN_0);
						instanceVar->timer[OPCUA_TM_OPEN_0] = TS_IDLE;

					}else {
						/* Intentionally left blank */
					};


					/* Action code for transition  */
					instanceVar->error = BadTcpMessageTypeInvalid; sendError(instanceVar);


					/* OnEntry code of state Disconnected */
					closeConnection(instanceVar->inst_id);

					/* adjust state variables  */
					instanceVar->stateVar = Disconnected;
					instanceVar->stateVarConnected = WaitForHello;
					opcuaTraceEvent(instanceVar->inst_id, 4U);
				}else{
					/* Intentionally left blank */
				} /*end of event selection */
			}
		break; /* end of case Connected  */

		default:
			/* Intentionally left blank */
		break;
	} /* end switch stateVar_root */
}

/* Initialize state machine */
void opcuaInitMachine(OPCUA_INSTANCEDATA_T * const instanceVar, OPCUA_INST_ID_T instId) {
	instanceVar->disconnectedEntry = 1U;
	instanceVar->stateVar = Disconnected;
	instanceVar->stateVarConnected = WaitForHello;
	instanceVar->stateVarOpen = Ready;

	instanceVar->inst_id = instId;
	/* Timers (UseTimerService) */
	{
		uint16_t timerId;
		for(timerId=0U; timerId<(uint16_t)OPCUA_TM_COUNT; timerId++){
			instanceVar->timer[timerId] = TS_IDLE;
		}
	}
	/* There are user defined instance variables. Intialization must be done by user code separately. */

}

/* Implementation of the reset machine function */
void opcuaResetMachine(OPCUA_INSTANCEDATA_T * const instanceVar) {
	instanceVar->disconnectedEntry = 1U;
	instanceVar->stateVar = Disconnected;
	instanceVar->stateVarConnected = WaitForHello;
	instanceVar->stateVarOpen = Ready;

	/* Timers (UseTimerService) */
	{
		uint16_t timerId;
		tsStopAll(instanceVar->timerService, instanceVar);
		for(timerId=0U; timerId<(uint16_t)OPCUA_TM_COUNT; timerId++){
			instanceVar->timer[timerId] = TS_IDLE;
		}
	}
}

/* Hand a timeout from the timer service to the machine. Ignored unless the timer runs,
   so a timeout of a timer the machine has stopped in the meantime has no effect. */
void opcuaSetTimeout(OPCUA_INSTANCEDATA_T * const instanceVar, uint16_t id) {
	if((id < (uint16_t)OPCUA_TM_COUNT) && (instanceVar->timer[id] == TS_RUNNING)){
		instanceVar->timer[id] = TS_EXPIRED;
	}
}

/* 1 while a timeout waits for a call of the machine without event (NO_MSG). */
uint8_t opcuaTimeoutPending(const OPCUA_INSTANCEDATA_T * const instanceVar) {
	uint16_t timerId;
	for(timerId=0U; timerId<(uint16_t)OPCUA_TM_COUNT; timerId++){
		if(instanceVar->timer[timerId] == TS_EXPIRED){
			return 1U;
		}
	}
	return 0U;
}
/* Helper(s) to reset history */
void opcuaResetHistoryConnected(OPCUA_INSTANCEDATA_T * const instanceVar){
	instanceVar->stateVarConnected=WaitForHello;
}
void opcuaResetHistoryOpen(OPCUA_INSTANCEDATA_T * const instanceVar){
	instanceVar->stateVarOpen=Ready;
}

/* Helper(s) to find out if the machine is in a certain state */

uint8_t opcuaIsInConnected(const OPCUA_INSTANCEDATA_T * const instanceVar) {
	return ((instanceVar->stateVar == Connected) ? (1U) : (0U));
}

uint8_t opcuaIsInDisconnected(const OPCUA_INSTANCEDATA_T * const instanceVar) {
	return ((instanceVar->stateVar == Disconnected) ? (1U) : (0U));
}

uint8_t opcuaIsInOpen(const OPCUA_INSTANCEDATA_T * const instanceVar) {
	return (((instanceVar->stateVarConnected == Open) && (instanceVar->stateVar == Connected)) ? (1U) : (0U));
}

uint8_t opcuaIsInReady(const OPCUA_INSTANCEDATA_T * const instanceVar) {
	return (((instanceVar->stateVarOpen == Ready) && (instanceVar->stateVarConnected == Open) && (instanceVar->stateVar == Connected)) ? (1U) : (0U));
}

uint8_t opcuaIsInWaitForHello(const OPCUA_INSTANCEDATA_T * const instanceVar) {
	return (((instanceVar->stateVarConnected == WaitForHello) && (instanceVar->stateVar == Connected)) ? (1U) : (0U));
}

uint8_t opcuaIsInWaitForOpen(const OPCUA_INSTANCEDATA_T * const instanceVar) {
	return (((instanceVar->stateVarConnected == WaitForOpen) && (instanceVar->stateVar == Connected)) ? (1U) : (0U));
}


/* Helper to get id of innermost active state */
OPCUA_STATES_T opcuaGetInnermostActiveState(const OPCUA_INSTANCEDATA_T * const instanceVar) {
    	OPCUA_STATES_T innermost;

	if(opcuaIsInReady(instanceVar) == 1U) {
    		innermost = Ready;
	} else if(opcuaIsInWaitForOpen(instanceVar) == 1U) {
    		innermost = WaitForOpen;
	} else if(opcuaIsInWaitForHello(instanceVar) == 1U) {
    		innermost = WaitForHello;
	} else if(opcuaIsInDisconnected(instanceVar) == 1U) {
    		innermost = Disconnected;
	} else {
    		innermost = __OPCUA_LAST_STATE__;
	}
	return innermost;
}

/* Helper to get the innermost active state of each active region */
uint8_t opcuaGetInnermostActiveStates(const OPCUA_INSTANCEDATA_T * const instanceVar, OPCUA_STATES_T * const states, uint8_t max) {
	uint8_t n = 0U;
	if((n < max) && (opcuaIsInDisconnected(instanceVar) == 1U)) {
		states[n] = Disconnected;
		n++;
	}
	if((n < max) && (opcuaIsInReady(instanceVar) == 1U)) {
		states[n] = Ready;
		n++;
	}
	if((n < max) && (opcuaIsInWaitForHello(instanceVar) == 1U)) {
		states[n] = WaitForHello;
		n++;
	}
	if((n < max) && (opcuaIsInWaitForOpen(instanceVar) == 1U)) {
		states[n] = WaitForOpen;
		n++;
	}
	return n;
}


