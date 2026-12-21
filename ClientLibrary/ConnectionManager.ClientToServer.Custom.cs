// <copyright file="ConnectionManager.ClientToServer.Custom.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.Client.Library;

using System;
using System.Buffers.Binary;
using System.Runtime.InteropServices;
using System.Text;
using MUnique.OpenMU.Network;
using MUnique.OpenMU.Network.Packets.ClientToServer;
using MUnique.OpenMU.Network.Xor;

/// <summary>
/// Extension methods to start writing messages of this namespace on a <see cref="IConnection"/>.
/// </summary>
public unsafe partial class ConnectionManager
{
    private static readonly Xor3Encryptor Xor3Encryptor = new(0);

    /// <summary>
    /// Sends a <see cref="LoginLongPassword" /> to this connection.
    /// </summary>
    /// <param name="handle">The handle of the connection.</param>
    /// <param name="username">The user name, "encrypted" with Xor3.</param>
    /// <param name="password">The password, "encrypted" with Xor3.</param>
    /// <param name="tickCount">The tick count.</param>
    /// <param name="clientVersion">The client version.</param>
    /// <param name="clientSerial">The client serial.</param>
    /// <remarks>
    /// Is sent by the client when: The player tries to log into the game.
    /// Causes reaction on server side: The server is authenticating the sent login name and password. If it's correct, the state of the player is proceeding to be logged in.
    /// </remarks>
    [UnmanagedCallersOnly(EntryPoint = "ConnectionManager_SendLogin")]
    public static void SendLogin(int handle, IntPtr username, IntPtr password, uint @tickCount, byte* @clientVersion, byte* @clientSerial)
    {
        if (!Connections.TryGetValue(handle, out var connection))
        {
            ManagedLog.Write(ManagedLog.Level.Error, $"NET: Login send skipped; connection handle={handle} not found");
            return;
        }

        try
        {
            var usernameStr = NativeInterop.PtrToWideString(@username)
                ?? throw new ArgumentNullException(nameof(username));
            var passwordStr = NativeInterop.PtrToWideString(@password)
                ?? throw new ArgumentNullException(nameof(password));
            ArgumentNullException.ThrowIfNull(@clientVersion);
            ArgumentNullException.ThrowIfNull(@clientSerial);

            const int usernameLength = 10;
            const int passwordLength = 20;
            if (Encoding.UTF8.GetByteCount(usernameStr) > usernameLength
                || Encoding.UTF8.GetByteCount(passwordStr) > passwordLength)
            {
                throw new ArgumentException("Login credentials exceed packet field length.");
            }

            connection.CreateAndSend(pipeWriter =>
            {
                Span<byte> usernameBytes = stackalloc byte[usernameLength];
                Span<byte> passwordBytes = stackalloc byte[passwordLength];
                usernameBytes.Clear();
                passwordBytes.Clear();
                Encoding.UTF8.GetBytes(usernameStr, usernameBytes);
                Encoding.UTF8.GetBytes(passwordStr, passwordBytes);
                Xor3Encryptor.Encrypt(usernameBytes);
                Xor3Encryptor.Encrypt(passwordBytes);

                var length = LoginLongPasswordRef.Length;
                var packet = new LoginLongPasswordRef(pipeWriter.GetSpan(length)[..length]);
                usernameBytes.CopyTo(packet.Username);
                passwordBytes.CopyTo(packet.Password);
                packet.TickCount = @tickCount;
                new Span<byte>(@clientVersion, packet.ClientVersion.Length).CopyTo(packet.ClientVersion);
                new Span<byte>(@clientSerial, packet.ClientSerial.Length).CopyTo(packet.ClientSerial);

                return length;
            });
            ManagedLog.Write(ManagedLog.Level.Info, $"NET: Login packet staged, handle={handle}, bytes={LoginLongPasswordRef.Length}");
        }
        catch (Exception ex)
        {
            ManagedLog.Write(ManagedLog.Level.Error, $"NET: Login packet staging failed, handle={handle}: {ex}");
        }
    }

    /// <summary>
    /// Sends a RoundTripRequest (C1 F5 0C) to this connection: the server answers it right away with a
    /// RoundTripResponse carrying the same token, so the time in between is the ping.
    /// </summary>
    /// <param name="handle">The handle of the connection.</param>
    /// <param name="token">The token the server sends back.</param>
    /// <remarks>
    /// shortcut: written by hand because the OpenMU packets package this library uses predates the packet;
    /// generate it from the package once a release has it.
    /// </remarks>
    [UnmanagedCallersOnly(EntryPoint = "ConnectionManager_SendRoundTripRequest")]
    public static void SendRoundTripRequest(int handle, uint token)
    {
        if (!Connections.TryGetValue(handle, out var connection))
        {
            return;
        }

        try
        {
            connection.CreateAndSend(pipeWriter =>
            {
                const int length = 8;
                var packet = pipeWriter.GetSpan(length)[..length];
                packet[0] = 0xC1;
                packet[1] = length;
                packet[2] = 0xF5;
                packet[3] = 0x0C;
                BinaryPrimitives.WriteUInt32LittleEndian(packet[4..], token);
                return length;
            });
        }
        catch (Exception ex)
        {
            ManagedLog.Write(ManagedLog.Level.Error, $"NET: Round trip request staging failed, handle={handle}: {ex}");
        }
    }

    /// <summary>
    /// Sends an InvasionStatusRequest (C1 FC 00) of the custom invasion status extension of the server.
    /// </summary>
    /// <param name="handle">The handle of the connection.</param>
    /// <remarks>
    /// Written by hand, because the packet is a custom extension which isn't part of the OpenMU packets package.
    /// </remarks>
    [UnmanagedCallersOnly(EntryPoint = "ConnectionManager_SendInvasionStatusRequest")]
    public static void SendInvasionStatusRequest(int handle)
    {
        if (!Connections.TryGetValue(handle, out var connection))
        {
            return;
        }

        try
        {
            connection.CreateAndSend(pipeWriter =>
            {
                const int length = 4;
                var packet = pipeWriter.GetSpan(length)[..length];
                packet[0] = 0xC1;
                packet[1] = length;
                packet[2] = 0xFC;
                packet[3] = 0x00;
                return length;
            });
        }
        catch (Exception ex)
        {
            ManagedLog.Write(ManagedLog.Level.Error, $"NET: Invasion status request staging failed, handle={handle}: {ex}");
        }
    }

    /// <summary>
    /// Sends a RouletteOpenRequest (C1 FB 00) of the custom roulette extension of the server.
    /// </summary>
    /// <param name="handle">The handle of the connection.</param>
    /// <remarks>
    /// Written by hand, because the packet is a custom extension which isn't part of the OpenMU packets package.
    /// </remarks>
    [UnmanagedCallersOnly(EntryPoint = "ConnectionManager_SendRouletteOpen")]
    public static void SendRouletteOpen(int handle)
    {
        if (!Connections.TryGetValue(handle, out var connection))
        {
            return;
        }

        try
        {
            connection.CreateAndSend(pipeWriter =>
            {
                const int length = 4;
                var packet = pipeWriter.GetSpan(length)[..length];
                packet[0] = 0xC1;
                packet[1] = length;
                packet[2] = 0xFB;
                packet[3] = 0x00;
                return length;
            });
        }
        catch (Exception ex)
        {
            ManagedLog.Write(ManagedLog.Level.Error, $"NET: Roulette request staging failed, handle={handle}: {ex}");
        }
    }

    /// <summary>
    /// Sends a RouletteSpinRequest (C1 FB 01) of the custom roulette extension of the server.
    /// </summary>
    /// <param name="handle">The handle of the connection.</param>
    /// <remarks>
    /// Written by hand, because the packet is a custom extension which isn't part of the OpenMU packets package.
    /// </remarks>
    [UnmanagedCallersOnly(EntryPoint = "ConnectionManager_SendRouletteSpin")]
    public static void SendRouletteSpin(int handle)
    {
        if (!Connections.TryGetValue(handle, out var connection))
        {
            return;
        }

        try
        {
            connection.CreateAndSend(pipeWriter =>
            {
                const int length = 4;
                var packet = pipeWriter.GetSpan(length)[..length];
                packet[0] = 0xC1;
                packet[1] = length;
                packet[2] = 0xFB;
                packet[3] = 0x01;
                return length;
            });
        }
        catch (Exception ex)
        {
            ManagedLog.Write(ManagedLog.Level.Error, $"NET: Roulette request staging failed, handle={handle}: {ex}");
        }
    }

    /// <summary>
    /// Sends a RouletteMultiSpinRequest (C1 FB 02) of the custom roulette extension of the server: several spins at once.
    /// </summary>
    /// <param name="handle">The handle of the connection.</param>
    /// <param name="count">The number of spins.</param>
    /// <remarks>
    /// Written by hand, because the packet is a custom extension which isn't part of the OpenMU packets package.
    /// </remarks>
    [UnmanagedCallersOnly(EntryPoint = "ConnectionManager_SendRouletteMultiSpin")]
    public static void SendRouletteMultiSpin(int handle, byte count)
    {
        if (!Connections.TryGetValue(handle, out var connection))
        {
            return;
        }

        try
        {
            connection.CreateAndSend(pipeWriter =>
            {
                const int length = 5;
                var packet = pipeWriter.GetSpan(length)[..length];
                packet[0] = 0xC1;
                packet[1] = length;
                packet[2] = 0xFB;
                packet[3] = 0x02;
                packet[4] = count;
                return length;
            });
        }
        catch (Exception ex)
        {
            ManagedLog.Write(ManagedLog.Level.Error, $"NET: Roulette request staging failed, handle={handle}: {ex}");
        }
    }

    /// <summary>
    /// Sends a JewelBankOpenRequest (C1 FA 00) of the custom jewel bank extension of the server.
    /// </summary>
    /// <param name="handle">The handle of the connection.</param>
    /// <remarks>
    /// Written by hand, because the packet is a custom extension which isn't part of the OpenMU packets package.
    /// </remarks>
    [UnmanagedCallersOnly(EntryPoint = "ConnectionManager_SendJewelBankOpen")]
    public static void SendJewelBankOpen(int handle)
    {
        if (!Connections.TryGetValue(handle, out var connection))
        {
            return;
        }

        try
        {
            connection.CreateAndSend(pipeWriter =>
            {
                const int length = 4;
                var packet = pipeWriter.GetSpan(length)[..length];
                packet[0] = 0xC1;
                packet[1] = length;
                packet[2] = 0xFA;
                packet[3] = 0x00;
                return length;
            });
        }
        catch (Exception ex)
        {
            ManagedLog.Write(ManagedLog.Level.Error, $"NET: Jewel bank open request staging failed, handle={handle}: {ex}");
        }
    }

    /// <summary>
    /// Sends a JewelBankDepositRequest (C1 FA 01) of the custom jewel bank extension of the server.
    /// </summary>
    /// <param name="handle">The handle of the connection.</param>
    /// <param name="jewelId">The id of the jewel in the configuration of the jewel bank.</param>
    /// <param name="count">The maximum number of jewels to deposit; 0 deposits all of the inventory.</param>
    /// <remarks>
    /// Written by hand, because the packet is a custom extension which isn't part of the OpenMU packets package.
    /// </remarks>
    [UnmanagedCallersOnly(EntryPoint = "ConnectionManager_SendJewelBankDeposit")]
    public static void SendJewelBankDeposit(int handle, byte jewelId, ushort count)
    {
        SendJewelBankRequest(handle, 0x01, jewelId, count, null);
    }

    /// <summary>
    /// Sends a JewelBankWithdrawRequest (C1 FA 02) of the custom jewel bank extension of the server.
    /// </summary>
    /// <param name="handle">The handle of the connection.</param>
    /// <param name="jewelId">The id of the jewel in the configuration of the jewel bank.</param>
    /// <param name="count">The number of jewels to withdraw.</param>
    /// <param name="asPacks">1, if the jewels are withdrawn as packs; otherwise 0.</param>
    /// <remarks>
    /// Written by hand, because the packet is a custom extension which isn't part of the OpenMU packets package.
    /// </remarks>
    [UnmanagedCallersOnly(EntryPoint = "ConnectionManager_SendJewelBankWithdraw")]
    public static void SendJewelBankWithdraw(int handle, byte jewelId, ushort count, byte asPacks)
    {
        SendJewelBankRequest(handle, 0x02, jewelId, count, asPacks);
    }

    private static void SendJewelBankRequest(int handle, byte subCode, byte jewelId, ushort count, byte? asPacks)
    {
        if (!Connections.TryGetValue(handle, out var connection))
        {
            return;
        }

        try
        {
            connection.CreateAndSend(pipeWriter =>
            {
                var length = asPacks is null ? 7 : 8;
                var packet = pipeWriter.GetSpan(length)[..length];
                packet[0] = 0xC1;
                packet[1] = (byte)length;
                packet[2] = 0xFA;
                packet[3] = subCode;
                packet[4] = jewelId;
                BinaryPrimitives.WriteUInt16LittleEndian(packet[5..], count);
                if (asPacks is { } packs)
                {
                    packet[7] = packs;
                }

                return length;
            });
        }
        catch (Exception ex)
        {
            ManagedLog.Write(ManagedLog.Level.Error, $"NET: Jewel bank request staging failed, handle={handle}: {ex}");
        }
    }

    /// <summary>
    /// Sends a VaultPageChangeRequest (C1 FD 00) of the custom vault pages extension of the server.
    /// </summary>
    /// <param name="handle">The handle of the connection.</param>
    /// <param name="page">The number of the page, starting at 1.</param>
    /// <remarks>
    /// Written by hand, because the packet is a custom extension which isn't part of the OpenMU packets package.
    /// </remarks>
    [UnmanagedCallersOnly(EntryPoint = "ConnectionManager_SendVaultPageChange")]
    public static void SendVaultPageChange(int handle, byte page)
    {
        if (!Connections.TryGetValue(handle, out var connection))
        {
            return;
        }

        try
        {
            connection.CreateAndSend(pipeWriter =>
            {
                const int length = 5;
                var packet = pipeWriter.GetSpan(length)[..length];
                packet[0] = 0xC1;
                packet[1] = length;
                packet[2] = 0xFD;
                packet[3] = 0x00;
                packet[4] = page;
                return length;
            });
        }
        catch (Exception ex)
        {
            ManagedLog.Write(ManagedLog.Level.Error, $"NET: Vault page request staging failed, handle={handle}: {ex}");
        }
    }
}
