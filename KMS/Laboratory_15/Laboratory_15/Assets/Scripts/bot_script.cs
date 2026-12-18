using System.Collections;
using UnityEngine;

public class bot_script : MonoBehaviour
{
    public float tank_hit_point = 1500f;

    public float moveSpeed = 2f;
    public float rotSpeedTank = 2f;
    public float rotSpeedBash = 3f;

    public Transform bash;
    public Transform stvol;
    public GameObject core;

    private bool canshoot = true;
    private TankShoot gun;
    private Rigidbody tankBody;

    void Start()
    {
        gun = stvol.GetComponent<TankShoot>();
        gun.corePrefab = core;
        tankBody = GetComponent<Rigidbody>();
    }

    void OnTriggerStay(Collider other)
    {
        if (!other.CompareTag("Player"))
        {
            return;
        }

        BoxCollider playerBody = other.GetComponent<BoxCollider>();
        if (playerBody == null)
        {
            return;
        }

        Vector3 direction = playerBody.bounds.center - transform.position;
        direction.y = 0f;
        float distance = direction.magnitude;

        float step = Time.fixedDeltaTime;
        bool moving = distance < 20f && distance > 16f;

        Quaternion bodyRotation = Quaternion.LookRotation(direction);
        if (moving)
        {
            tankBody.MoveRotation(Quaternion.Slerp(tankBody.rotation, bodyRotation, step * rotSpeedTank));
            tankBody.MovePosition(tankBody.position + direction.normalized * (moveSpeed * step));
        }

        Quaternion towerRotation = Quaternion.LookRotation(direction) * Quaternion.Euler(0f, 180f, 0f);
        bash.rotation = Quaternion.Slerp(bash.rotation, towerRotation, step * rotSpeedBash);

        Vector3 aim = playerBody.bounds.center - stvol.position;
        float pitch = Mathf.Atan2(-aim.y, new Vector2(aim.x, aim.z).magnitude) * Mathf.Rad2Deg;
        Quaternion barrelRotation = Quaternion.Euler(0f, 180f, 0f) * Quaternion.AngleAxis(Mathf.Clamp(pitch, -20f, 15f), Vector3.right);
        stvol.localRotation = Quaternion.Slerp(stvol.localRotation, barrelRotation, step * rotSpeedBash);

        if (canshoot && CoreMove.FindHit(stvol.position, stvol.forward, 40f, transform, out RaycastHit hit) && hit.collider == playerBody)
        {
            StartCoroutine(botshoot());
        }
    }

    public void TakeDamage(Vector3 hitPoint)
    {
        if (tank_hit_point <= 0f)
        {
            return;
        }

        float damage = Random.Range(300f, 700f);
        tank_hit_point -= damage;

        int damageInt = Mathf.RoundToInt(damage);
        int hpLeft = Mathf.Max(0, Mathf.RoundToInt(tank_hit_point));

        Debug.Log($"[Bot] Получен урон: -{damageInt}, осталось HP: {hpLeft}");
        SpawnDamagePopup(hitPoint + Vector3.up * 2f, damageInt);

        if (tank_hit_point <= 0f)
        {
            Destroy(gameObject);
        }
    }

    public static void SpawnDamagePopup(Vector3 worldPos, int damageInt)
    {
        Vector3 offset = new Vector3(Random.Range(-0.35f, 0.35f), 0f, Random.Range(-0.35f, 0.35f));
        bool isHighDamage = damageInt > 600;
        Color color = isHighDamage ? new Color(1f, 0.22f, 0.22f) : Color.white;
        int fontSize = isHighDamage ? 23 : 18;

        DamagePopupView.Spawn(worldPos + offset, "-" + damageInt, color, fontSize, 1.25f);
    }

    IEnumerator botshoot()
    {
        canshoot = false;
        gun.Fire(true);
        yield return new WaitForSeconds(3f);
        canshoot = true;
    }

    private class DamagePopupView : MonoBehaviour
    {
        private string text;
        private Color baseColor;
        private int fontSize;
        private float elapsed;
        private float duration;
        private GUIStyle textStyle;
        private GUIStyle shadowStyle;

        public static void Spawn(Vector3 worldPos, string text, Color color, int fontSize, float duration)
        {
            GameObject popupObj = new GameObject("DamagePopup");
            popupObj.transform.position = worldPos;

            DamagePopupView view = popupObj.AddComponent<DamagePopupView>();
            view.text = text;
            view.baseColor = color;
            view.fontSize = fontSize;
            view.duration = duration;
            view.elapsed = 0f;
        }

        void Update()
        {
            elapsed += Time.deltaTime;
            float t = Mathf.Clamp01(elapsed / duration);
            float speed = Mathf.Lerp(2.2f, 0.5f, t);
            transform.position += Vector3.up * (speed * Time.deltaTime);

            if (elapsed >= duration)
            {
                Destroy(gameObject);
            }
        }

        void OnGUI()
        {
            Camera cam = Camera.main != null ? Camera.main : Camera.current;
            if (cam == null)
            {
                return;
            }

            Vector3 screenPos = cam.WorldToScreenPoint(transform.position);
            if (screenPos.z <= 0f)
            {
                return;
            }

            if (textStyle == null)
            {
                textStyle = new GUIStyle(GUI.skin.label)
                {
                    fontSize = fontSize,
                    fontStyle = FontStyle.Bold,
                    alignment = TextAnchor.MiddleCenter
                };
                shadowStyle = new GUIStyle(textStyle);
            }

            float appearDuration = 0.18f;
            float disappearDuration = 0.38f;
            float remaining = duration - elapsed;

            float alpha = 1f;
            float scale = 1f;

            if (elapsed < appearDuration)
            {
                float p = Mathf.Clamp01(elapsed / appearDuration);
                alpha = Mathf.SmoothStep(0f, 1f, p);
                scale = p < 0.6f
                    ? Mathf.Lerp(0.55f, 1.18f, p / 0.6f)
                    : Mathf.Lerp(1.18f, 1.0f, (p - 0.6f) / 0.4f);
            }
            else if (remaining < disappearDuration)
            {
                float p = Mathf.Clamp01(remaining / disappearDuration);
                alpha = Mathf.SmoothStep(0f, 1f, p);
                scale = Mathf.Lerp(0.85f, 1.0f, p);
            }

            float x = screenPos.x;
            float y = Screen.height - screenPos.y;

            Matrix4x4 prevMatrix = GUI.matrix;
            GUIUtility.ScaleAroundPivot(new Vector2(scale, scale), new Vector2(x, y));

            shadowStyle.normal.textColor = new Color(0f, 0f, 0f, alpha * 0.75f);
            textStyle.normal.textColor = new Color(baseColor.r, baseColor.g, baseColor.b, alpha);

            GUI.Label(new Rect(x - 58.5f, y - 16.5f, 120f, 36f), text, shadowStyle);
            GUI.Label(new Rect(x - 60f, y - 18f, 120f, 36f), text, textStyle);

            GUI.matrix = prevMatrix;
        }
    }
}
