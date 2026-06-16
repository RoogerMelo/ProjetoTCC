declare
    v_comando public.comandos%rowtype;
    v_sessao public.sessoes%rowtype;
    v_armario public.armarios%rowtype;

    v_novo_comando_id uuid;
    v_tipo_abertura public.tipo_comando;
    v_novo_status_sessao public.status_sessao;
    v_sensor_id_esperado integer;

    v_motivo text;
begin
    select *
    into v_comando
    from public.comandos
    where id = p_comando_id
      and dispositivo_id = p_dispositivo_id
    for update;

    if v_comando.id is null then
        raise exception 'Comando não encontrado para este dispositivo.';
    end if;

    if v_comando.status <> 'em_execucao' then
        raise exception 'Comando não está em execução. Status atual: %', v_comando.status;
    end if;

    if v_comando.tipo not in ('verificar_biometria_inicio', 'verificar_biometria_retirada') then
        raise exception 'Comando não é de verificação biométrica. Tipo atual: %', v_comando.tipo;
    end if;

    select *
    into v_sessao
    from public.sessoes
    where id = v_comando.sessao_id
    for update;

    if v_sessao.id is null then
        raise exception 'Sessão vinculada ao comando não encontrada.';
    end if;

    select *
    into v_armario
    from public.armarios
    where id = v_comando.armario_id
    for update;

    if v_armario.id is null then
        raise exception 'Armário vinculado ao comando não encontrado.';
    end if;

    if v_armario.dispositivo_id is distinct from p_dispositivo_id then
        raise exception 'Armário não pertence ao dispositivo informado.';
    end if;

    select b.sensor_id
    into v_sensor_id_esperado
    from public.biometrias b
    where b.id = v_sessao.biometria_id
      and b.dispositivo_id = p_dispositivo_id
      and b.status = 'ativa'
    limit 1;

    if v_sessao.biometria_id is not null and v_sensor_id_esperado is null then
        raise exception 'Biometria ativa da sessão não encontrada para este dispositivo.';
    end if;

  
    if p_digital_valida is false
       or (
            p_digital_valida is true
            and v_sensor_id_esperado is not null
            and p_sensor_id is distinct from v_sensor_id_esperado
       ) then

        v_motivo := case
            when p_digital_valida is false then
                'digital_invalida'
            else
                'sensor_id_nao_corresponde'
        end;

        update public.comandos
        set status = 'falhou',
            executado_em = now(),
            atualizado_em = now(),
            mensagem_erro = case
                when p_digital_valida is false then
                    'Digital inválida.'
                else
                    'Digital validada pelo sensor, mas não corresponde à biometria esperada.'
            end,
            diagnostico = coalesce(p_diagnostico, '{}'::jsonb)
                || jsonb_build_object(
                    'motivo', v_motivo,
                    'sensor_id_lido', p_sensor_id,
                    'sensor_id_esperado', v_sensor_id_esperado
                )
        where id = p_comando_id;

        update public.sessoes
        set status = 'aguardando_nova_tentativa',
            atualizado_em = now()
        where id = v_comando.sessao_id;

        update public.armarios
        set status = 'em_uso',
            atualizado_em = now()
        where id = v_comando.armario_id
          and status not in ('bloqueado', 'manutencao_requerida');

        insert into public.eventos (
            armario_id,
            usuario_id,
            sessao_id,
            comando_id,
            dispositivo_id,
            tipo,
            descricao,
            origem,
            diagnostico
        )
        values (
            v_comando.armario_id,
            v_comando.usuario_id,
            v_comando.sessao_id,
            v_comando.id,
            v_comando.dispositivo_id,
            'biometria_invalida',
            case
                when v_comando.tipo = 'verificar_biometria_inicio' then
                    'Biometria inválida no início do uso. Sessão aguardando nova tentativa.'
                else
                    'Biometria inválida na retirada. Sessão aguardando nova tentativa.'
            end,
            'esp32',
            jsonb_build_object(
                'tipo_comando', v_comando.tipo,
                'motivo', v_motivo,
                'sensor_id_lido', p_sensor_id,
                'sensor_id_esperado', v_sensor_id_esperado,
                'status_sessao_resultante', 'aguardando_nova_tentativa',
                'status_armario_resultante', 'em_uso',
                'diagnostico', coalesce(p_diagnostico, '{}'::jsonb)
            )
        );

        return jsonb_build_object(
            'ok', false,
            'comando_id', p_comando_id,
            'status_comando', 'falhou',
            'tipo_comando', v_comando.tipo,
            'motivo', v_motivo,
            'sensor_id_lido', p_sensor_id,
            'sensor_id_esperado', v_sensor_id_esperado,
            'status_sessao', 'aguardando_nova_tentativa',
            'status_armario', 'em_uso'
        );
    end if;


    if v_comando.tipo = 'verificar_biometria_inicio' then
        v_tipo_abertura := 'abrir_para_deposito';
        v_novo_status_sessao := 'aguardando_abertura';
    else
        v_tipo_abertura := 'abrir_para_retirada';
        v_novo_status_sessao := 'aguardando_retirada';
    end if;

    update public.comandos
    set status = 'concluido',
        executado_em = now(),
        atualizado_em = now(),
        diagnostico = coalesce(p_diagnostico, '{}'::jsonb)
            || jsonb_build_object(
                'sensor_id_lido', p_sensor_id,
                'sensor_id_esperado', v_sensor_id_esperado
            )
    where id = p_comando_id;

    update public.sessoes
    set status = v_novo_status_sessao,
        atualizado_em = now()
    where id = v_comando.sessao_id;

    insert into public.eventos (
        armario_id,
        usuario_id,
        sessao_id,
        comando_id,
        dispositivo_id,
        tipo,
        descricao,
        origem,
        diagnostico
    )
    values (
        v_comando.armario_id,
        v_comando.usuario_id,
        v_comando.sessao_id,
        v_comando.id,
        v_comando.dispositivo_id,
        'biometria_validada',
        'Digital validada pelo ESP32.',
        'esp32',
        jsonb_build_object(
            'sensor_id_lido', p_sensor_id,
            'sensor_id_esperado', v_sensor_id_esperado,
            'locker_local_id', v_armario.locker_local_id
        )
    );

    insert into public.comandos (
        armario_id,
        usuario_id,
        sessao_id,
        dispositivo_id,
        tipo,
        status,
        tentativas,
        max_tentativas,
        payload,
        expira_em
    )
    values (
        v_comando.armario_id,
        v_comando.usuario_id,
        v_comando.sessao_id,
        v_comando.dispositivo_id,
        v_tipo_abertura,
        'pendente',
        0,
        3,
        jsonb_build_object(
            'origem', 'supabase',
            'acao', v_tipo_abertura,
            'armario_id', v_comando.armario_id,
            'dispositivo_id', v_comando.dispositivo_id,
            'locker_local_id', v_armario.locker_local_id,
            'sensor_id_validado', p_sensor_id,
            'sensor_id_esperado', v_sensor_id_esperado
        ),
        now() + interval '5 minutes'
    )
    returning id into v_novo_comando_id;

    return jsonb_build_object(
        'ok', true,
        'comando_id', p_comando_id,
        'status_comando', 'concluido',
        'status_sessao', v_novo_status_sessao,
        'novo_comando_id', v_novo_comando_id,
        'novo_tipo_comando', v_tipo_abertura,
        'locker_local_id', v_armario.locker_local_id,
        'sensor_id_lido', p_sensor_id,
        'sensor_id_esperado', v_sensor_id_esperado
    );
end;

