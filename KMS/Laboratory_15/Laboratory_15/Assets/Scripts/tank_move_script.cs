using UnityEngine;

public class tank_move_script : MonoBehaviour
{
    private float min_speed = 0f;
    private float max_speed = 100f;
    private bool show_panel = true;

    public float tank_hit_point = 1500f;
    private float max_hit_point;

    [Range(0f, 1f)]
    public float engine_volume = 0.05f;
    public float mouse_sensivity = 2f;
    private float move_speed = 10f;
    public float turn_speed = 60f;
    public float tower_smooth_speed = 2.5f;
    public float barrel_smooth_speed = 1.2f;

    public float scope_fov = 22f;
    public float scope_sensivity_multiplier = 0.45f;
    public Vector3 scope_camera_offset = new Vector3(0f, 0.5f, 1.5f);
    public float scope_zoom_speed = 12f;

    public Transform tank_tower;
    public Transform tank_barrel;
    public Transform camera_pivot;
    public AudioSource engine_audio;


    public float min_camera_angel = -35f;
    public float max_camera_angel = 65f;
    public float start_camera_angel = 18f;
    public float camera_height = 4f;


    public float barrel_min_angel = -6f;
    public float barrel_max_angel = 20f;


    private float move_input;
    private float turn_input;
    private float camera_horizontal_angle;
    private float camera_vertical_angle = 18f;
    private float tower_horizontal_angle;
    private float barrel_vertical_angel;

    private bool is_aiming = false;
    private Camera main_camera;
    private Vector3 normal_cam_local_pos;
    private Quaternion normal_cam_local_rot = Quaternion.identity;
    private float normal_cam_fov = 60f;
    private Texture2D scope_vignette_tex;
    private Texture2D solid_tex;


    void Start()
    {
        max_hit_point = tank_hit_point;
        camera_horizontal_angle = Mathf.Atan2(transform.forward.x, transform.forward.z) * Mathf.Rad2Deg; // 57.2958
        tower_horizontal_angle = camera_horizontal_angle;

        main_camera = camera_pivot != null ? camera_pivot.GetComponentInChildren<Camera>() : Camera.main;
        if (main_camera == null)
        {
            main_camera = Camera.main;
        }
        if (main_camera != null)
        {
            normal_cam_local_pos = main_camera.transform.localPosition;
            normal_cam_local_rot = main_camera.transform.localRotation;
            normal_cam_fov = main_camera.fieldOfView;
        }
    }

    public void TakeDamage(Vector3 hitPoint)
    {
        if (tank_hit_point <= 0f)
        {
            return;
        }

        float damage = Random.Range(300f, 700f);
        tank_hit_point = Mathf.Max(0f, tank_hit_point - damage);

        int damageInt = Mathf.RoundToInt(damage);
        int hpLeft = Mathf.RoundToInt(tank_hit_point);

        Debug.Log($"[Player] Получен урон: -{damageInt}, осталось HP: {hpLeft}");
        bot_script.SpawnDamagePopup(hitPoint + Vector3.up * 2f, damageInt);

        if (tank_hit_point <= 0f)
        {
            is_aiming = false;
            if (main_camera != null)
            {
                main_camera.transform.localPosition = normal_cam_local_pos;
                main_camera.transform.localRotation = normal_cam_local_rot;
                main_camera.fieldOfView = normal_cam_fov;
            }
            if (camera_pivot != null)
            {
                camera_pivot.SetParent(null, true);
            }
            Destroy(gameObject);
        }
    }

    void OnGUI()
    {
        string hpText = $"HP: {Mathf.CeilToInt(tank_hit_point)} / {Mathf.CeilToInt(max_hit_point)}";

        if (is_aiming)
        {
            DrawScopeOverlay();
            GUI.Box(new Rect(15, 15, 155, 48), $"ПРИЦЕЛ [C]\n{hpText}");
            return;
        }

        if (show_panel)
        {
            GUI.Box(new Rect(15, 15, 250, 162), "Панель управления");
            GUI.Label(new Rect(25, 40, 230, 22), hpText);
            GUI.Label(new Rect(25, 84, 230, 22), $"Скорость танка: {move_speed:f1}");

            move_speed = GUI.HorizontalSlider(new Rect(25, 110, 230, 20), move_speed, min_speed, max_speed);

            if (GUI.Button(new Rect(145, 138, 110, 28), "Скрыть"))
            {
                show_panel = false;
            }
        }
        else
        {
            if (GUI.Button(new Rect(15, 15, 190, 30), "Панель управления"))
            {
                show_panel = true;
            }
            GUI.Box(new Rect(215, 15, 130, 30), hpText);
        }
    }

    void DrawScopeOverlay()
    {
        EnsureScopeTextures();

        float w = Screen.width;
        float h = Screen.height;
        float cx = w * 0.5f;
        float cy = h * 0.5f;
        float size = Mathf.Min(w, h);
        float halfSize = size * 0.5f;
        float left = cx - halfSize;
        float top = cy - halfSize;
        float radius = size * 0.475f;

        Color maskColor = new Color(0f, 0f, 0f, 0.85f);
        if (left > 0f)
        {
            DrawSolidRect(new Rect(0f, 0f, left, h), maskColor);
            DrawSolidRect(new Rect(left + size, 0f, w - (left + size), h), maskColor);
        }
        if (top > 0f)
        {
            DrawSolidRect(new Rect(left, 0f, size, top), maskColor);
            DrawSolidRect(new Rect(left, top + size, size, h - (top + size)), maskColor);
        }

        GUI.DrawTexture(new Rect(left, top, size, size), scope_vignette_tex);

        Color lineColor = new Color(1f, 1f, 1f, 0.78f);
        const float centerGap = 26f;

        DrawSolidRect(new Rect(cx - radius, cy - 0.5f, radius - centerGap, 1f), lineColor);
        DrawSolidRect(new Rect(cx + centerGap, cy - 0.5f, radius - centerGap, 1f), lineColor);
        DrawSolidRect(new Rect(cx - 0.5f, cy - radius, 1f, radius - centerGap), lineColor);
        DrawSolidRect(new Rect(cx - 0.5f, cy + centerGap, 1f, radius - centerGap), lineColor);

        float[] hTicks = { 55f, 95f, 135f, 175f };
        foreach (float d in hTicks)
        {
            if (d >= radius - 8f) continue;
            DrawSolidRect(new Rect(cx - d, cy - 5f, 1f, 10f), lineColor);
            DrawSolidRect(new Rect(cx + d, cy - 5f, 1f, 10f), lineColor);
        }

        float[] vTicks = { 48f, 78f, 108f, 138f };
        float[] vWidths = { 16f, 10f, 16f, 10f };
        for (int i = 0; i < vTicks.Length; i++)
        {
            float d = vTicks[i];
            if (d >= radius - 8f) continue;
            float halfW = vWidths[i] * 0.5f;
            DrawSolidRect(new Rect(cx - halfW, cy + d, vWidths[i], 1f), lineColor);
        }

        DrawSolidRect(new Rect(cx - 3f, cy - 3f, 6f, 6f), new Color(0f, 0f, 0f, 0.85f));
        DrawSolidRect(new Rect(cx - 2f, cy - 2f, 4f, 4f), new Color(1f, 1f, 1f, 0.95f));
    }

    void DrawSolidRect(Rect rect, Color color)
    {
        Color prev = GUI.color;
        GUI.color = color;
        GUI.DrawTexture(rect, solid_tex);
        GUI.color = prev;
    }

    void EnsureScopeTextures()
    {
        if (solid_tex == null)
        {
            solid_tex = new Texture2D(1, 1, TextureFormat.RGBA32, false);
            solid_tex.SetPixel(0, 0, Color.white);
            solid_tex.Apply(false);
        }

        if (scope_vignette_tex == null)
        {
            const int texSize = 256;
            scope_vignette_tex = new Texture2D(texSize, texSize, TextureFormat.RGBA32, false)
            {
                filterMode = FilterMode.Bilinear,
                wrapMode = TextureWrapMode.Clamp
            };

            Color32[] pixels = new Color32[texSize * texSize];
            float center = (texSize - 1) * 0.5f;
            float innerR = texSize * 0.455f;
            float outerR = texSize * 0.48f;

            for (int y = 0; y < texSize; y++)
            {
                float dy = y - center;
                int row = y * texSize;
                for (int x = 0; x < texSize; x++)
                {
                    float dx = x - center;
                    float dist = Mathf.Sqrt(dx * dx + dy * dy);
                    float edge = Mathf.Clamp01((dist - innerR) / (outerR - innerR));
                    byte a = (byte)Mathf.RoundToInt(Mathf.SmoothStep(0f, 1f, edge) * 0.85f * 255f);
                    pixels[row + x] = new Color32(0, 0, 0, a);
                }
            }

            scope_vignette_tex.SetPixels32(pixels);
            scope_vignette_tex.Apply(false);
        }
    }

    void Update()
    {
        if (Input.GetKeyDown(KeyCode.Tab))
        {
            bool is_locked = (CursorLockMode.Locked == Cursor.lockState);
            Cursor.lockState = is_locked ? CursorLockMode.None : CursorLockMode.Locked;
            Cursor.visible = is_locked;
        }

        if (Input.GetKeyDown(KeyCode.C))
        {
            is_aiming = !is_aiming;
        }

        float v_min = is_aiming ? Mathf.Max(min_camera_angel, -20f) : min_camera_angel;
        float v_max = is_aiming ? Mathf.Min(max_camera_angel, 25f) : max_camera_angel;

        if (Cursor.lockState == CursorLockMode.Locked)
        {
            float current_sens = is_aiming ? mouse_sensivity * scope_sensivity_multiplier : mouse_sensivity;
            camera_horizontal_angle = Mathf.Repeat(camera_horizontal_angle + Input.GetAxis("Mouse X") * current_sens, 360f);
            camera_vertical_angle = Mathf.Clamp(camera_vertical_angle - Input.GetAxis("Mouse Y") * current_sens, v_min, v_max);
        }
        else
        {
            camera_vertical_angle = Mathf.Clamp(camera_vertical_angle, v_min, v_max);
        }

        move_input = Input.GetAxis("Vertical");
        turn_input = Input.GetAxis("Horizontal");

        transform.Translate(Vector3.forward * move_input * move_speed * Time.deltaTime, Space.Self);
        transform.Rotate(0f, turn_input * turn_speed * Time.deltaTime, 0f, Space.World);

        if (camera_pivot != null)
        {
            camera_pivot.position = transform.position + Vector3.up * camera_height;
            camera_pivot.rotation = Quaternion.Euler(camera_vertical_angle, camera_horizontal_angle, 0f);
        }

        if (!Input.GetMouseButton(1))
        {
            float desired_yaw = camera_horizontal_angle;
            float desired_pitch = -camera_vertical_angle;

            if (is_aiming && main_camera != null && tank_barrel != null)
            {
                Ray aimRay = main_camera.ViewportPointToRay(new Vector3(0.5f, 0.5f, 0f));
                bool hitFound = CoreMove.FindHit(aimRay.origin, aimRay.direction, 500f, transform, out RaycastHit aimHit);
                Vector3 aimPoint = hitFound
                    ? aimHit.point
                    : aimRay.origin + aimRay.direction * 500f;
                if (hitFound && aimHit.distance < 5f)
                {
                    aimPoint = aimRay.origin + aimRay.direction * 5f;
                }

                Vector3 toTarget = aimPoint - tank_barrel.position;
                if (toTarget.sqrMagnitude > 0.01f)
                {
                    desired_yaw = Mathf.Atan2(toTarget.x, toTarget.z) * Mathf.Rad2Deg;
                    float horizDist = new Vector2(toTarget.x, toTarget.z).magnitude;
                    desired_pitch = Mathf.Atan2(toTarget.y, horizDist) * Mathf.Rad2Deg;
                }
            }

            tower_horizontal_angle = Mathf.MoveTowardsAngle(tower_horizontal_angle, desired_yaw, tower_smooth_speed * 10f * Time.deltaTime);
            float target = Mathf.Clamp(desired_pitch, barrel_min_angel, barrel_max_angel);
            barrel_vertical_angel = Mathf.MoveTowards(barrel_vertical_angel, target, barrel_smooth_speed * 10f * Time.deltaTime);
        }

        if (tank_tower != null)
        {
            tank_tower.rotation = Quaternion.Euler(0f, tower_horizontal_angle + 180f, 0f);
        }

        if (tank_barrel != null)
        {
            tank_barrel.localRotation = Quaternion.Euler(0f, 180f, 0f) * Quaternion.AngleAxis(-barrel_vertical_angel, Vector3.right);
        }

        if (main_camera != null)
        {
            Vector3 target_pos = is_aiming ? scope_camera_offset : normal_cam_local_pos;
            float target_fov = is_aiming ? scope_fov : normal_cam_fov;
            float lerp_t = Mathf.Clamp01(Time.deltaTime * scope_zoom_speed);

            main_camera.transform.localPosition = Vector3.Lerp(main_camera.transform.localPosition, target_pos, lerp_t);
            main_camera.transform.localRotation = Quaternion.Slerp(main_camera.transform.localRotation, normal_cam_local_rot, lerp_t);
            main_camera.fieldOfView = Mathf.Lerp(main_camera.fieldOfView, target_fov, lerp_t);
        }

        UpdateEngineSound(Time.deltaTime);
    }

    void UpdateEngineSound(float delta_time)
    {
        float activity = Mathf.Max(Mathf.Abs(move_input), Mathf.Abs(turn_input));
        if (activity > 0.01f && !engine_audio.isPlaying)
        {
            engine_audio.Play();
        }

        engine_audio.volume = Mathf.MoveTowards(engine_audio.volume, activity > 0.03f ? engine_volume : 0f, delta_time * 0.3f);

        if (activity <= 0.03f && engine_audio.volume <= 0f && engine_audio.isPlaying)
        {
            engine_audio.Stop();
        }
    }

    void OnDestroy()
    {
        if (scope_vignette_tex != null)
        {
            Destroy(scope_vignette_tex);
        }
        if (solid_tex != null)
        {
            Destroy(solid_tex);
        }
    }
}
